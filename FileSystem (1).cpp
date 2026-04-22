//
// NOM PRENOM: Cédric Chagnon
// IDUL: CECHA104
//
#include "FileSystem.h"
#include "Inode.h"
#include "BlockDevice.h"

const size_t NB_BLOCKS = 64;
const size_t BLOCK_SIZE = 1024;

FileSystem::FileSystem(BlockDevice &dev) : device(dev) {
    freeBitmap = std::vector<bool>(NB_BLOCKS, true);
}

void FileSystem::Compact() {
    // TODO: Prendre l'autre
}

std::vector<size_t> FileSystem::AllocateBlocks(size_t nbBlocs) {
    size_t blocksLeftToAllocate = nbBlocs;
    std::vector<size_t> allocatedBlocks;
    for (size_t i = 0; i < freeBitmap.size(); i++) {
        if (blocksLeftToAllocate == 0) {
            break;
        }

        if (freeBitmap[i]) {
            allocatedBlocks.push_back(i);
            blocksLeftToAllocate--;
        }
    }

    // Si blocksLeftToAllocate est > 0 à la fin de la boucle,
    // alors il n'y avait pas assez de blocs libres à allouer
    if (blocksLeftToAllocate > 0) {
        return std::vector<size_t>(0); // Retourne vecteur vide
    }

    for (auto i: allocatedBlocks) {
        freeBitmap[i] = false;
    }

    return allocatedBlocks;
}

void FileSystem::FreeBlocks(const std::vector<size_t> &blocks) {
    for (auto i: blocks) {
        freeBitmap[i] = true;
    }
}

bool FileSystem::Create(const std::string &filename, size_t sizeInBytes) {
    if (auto iterator = root.find(filename); iterator != root.end()) {
        std::cerr << "ERREUR: Le fichier \"" << filename << "\" existe déjà." << std::endl;
        return false;
    }

    size_t sizeInBlocks = (sizeInBytes + (BLOCK_SIZE - 1)) / BLOCK_SIZE;

    std::vector<size_t> allocatedBlocks = AllocateBlocks(sizeInBlocks);

    if (allocatedBlocks.size() == 0) {
        std::cerr << "ERREUR: Pas assez de blocs libres pour cette allocation." << std::endl;
        return false;
    }

    Inode fileInode;
    fileInode.fileName = filename;
    fileInode.fileSize = sizeInBytes;
    fileInode.blockList = allocatedBlocks;

    root.insert(std::make_pair(filename, fileInode));

    std::cout << "Fichier " << filename << " créé, taille " << sizeInBytes << " octets, blocs alloués = " << sizeInBlocks << std::endl;
    return true;
}

bool FileSystem::Write(const std::string &filename, size_t offset, const std::string &data) {
    Inode fileInode;

    if (auto iterator = root.find(filename); iterator != root.end()) {
        fileInode = root.at(filename);
    } else {
        std::cerr << "ERREUR: Le fichier \"" << filename << "\" n'existe pas." << std::endl;
        return false;
    }

    if (data.size() + offset > fileInode.fileSize) {
        std::cerr << "ERREUR: Les données à écrire dépassent la taille du fichier." << std::endl;
    }

    size_t firstBlockIndex = offset / BLOCK_SIZE;
    size_t dataLeftToWrite = data.size();
    size_t remainingOffset = offset % BLOCK_SIZE;

    for (size_t i = firstBlockIndex; i < fileInode.blockList.size(); i++) {
        if (dataLeftToWrite == 0) {
            break;
        }
        char buffer[BLOCK_SIZE];
        device.ReadBlock(fileInode.blockList[i], buffer);
        for (size_t j = remainingOffset; j < BLOCK_SIZE; j++) {
            if (dataLeftToWrite == 0) {
                break;
            }
            buffer[j] = data[j-remainingOffset];
            dataLeftToWrite--;
        }
        remainingOffset = 0;
        device.WriteBlock(fileInode.blockList[i], buffer);
    }

    std::cout << "Write dans " << filename << " (" << data.size() << " octets)" << std::endl;
    return true;
}

bool FileSystem::Read(const std::string &filename, size_t offset, size_t length, std::string &outData) {
    Inode fileInode;

    if (auto iterator = root.find(filename); iterator != root.end()) {
        fileInode = root.at(filename);
    } else {
        std::cerr << "ERREUR: Le fichier \"" << filename << "\" n'existe pas." << std::endl;
        return false;
    }

    if (length + offset > fileInode.fileSize) {
        std::cerr << "ERREUR: Les données à lire dépassent la taille du fichier." << std::endl;
    }

    size_t firstBlockIndex = offset / BLOCK_SIZE;
    size_t dataLeftToRead = length;
    size_t remainingOffset = offset % BLOCK_SIZE;

    for (size_t i = firstBlockIndex; i < fileInode.blockList.size(); i++) {
        if (dataLeftToRead == 0) {
            break;
        }
        char buffer[BLOCK_SIZE];
        device.ReadBlock(fileInode.blockList[i], buffer);
        for (size_t j = remainingOffset; j < BLOCK_SIZE; j++) {
            if (dataLeftToRead == 0) {
                break;
            }
            if (buffer[j]) {
                outData += buffer[j];
            } else {
                outData += ' ';
            }
            dataLeftToRead--;
        }

        remainingOffset = 0;
    }

    std::cout << "Read dans " << filename << " (" << length << " octets)" << std::endl;
    return true;
}

bool FileSystem::Delete(const std::string &filename) {
    if (auto iterator = root.find(filename); iterator != root.end()) {
        FreeBlocks(root.at(filename).blockList);
        root.erase(iterator);

        std::cout << "Fichier " << filename << " supprimé" << std::endl;
        return true;
    }

    std::cerr << "ERREUR: Le fichier \"" << filename << "\" n'existe pas." << std::endl;
    return true;
}

void FileSystem::List() {
    std::cout << "Liste des fichiers :" << std::endl;

    if (root.empty()) {
        std::cout << "Il n'y a aucun fichier." << std::endl;
        return;
    }

    for (auto i: root) {
        std::cout << " - " << i.first << " : size " << i.second.fileSize << ", nbBlocs=" << i.second.blockList.size() << std::endl;
    }
}
