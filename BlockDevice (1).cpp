//
// NOM PRENOM: Cédric Chagnon
// IDUL: CECHA104
//
#include "BlockDevice.h"

const size_t DISK_SIZE = 64 * 1024;
const size_t BLOCK_SIZE = 1024;

BlockDevice::BlockDevice() {
    // Initialise le disque comme vecteur avec 65536 éléments
    // Puisque char est un octet, ça fait 64 Ko de données
    disk = std::vector<char>(DISK_SIZE, 0);
}

bool BlockDevice::ReadBlock(size_t blockIndex, char* buffer) {
    if (blockIndex >= DISK_SIZE / BLOCK_SIZE) {
        std::cerr << "ERREUR: Tentative de lecture dans un bloc hors de portée." << std::endl;
        return false;
    }

    size_t placeInDisk = blockIndex * BLOCK_SIZE;

    for (size_t i = 0; i < BLOCK_SIZE; i++) {
        buffer[i] = disk[placeInDisk+i];
    }

    return true;
}

bool BlockDevice::WriteBlock(size_t blockIndex, const char* data) {
    if (blockIndex >= DISK_SIZE / BLOCK_SIZE) {
        std::cerr << "ERREUR: Tentative d'écriture dans un bloc hors de portée." << std::endl;
        return false;
    }

    size_t placeInDisk = blockIndex * BLOCK_SIZE;

    for (size_t i = 0; i < BLOCK_SIZE; i++) {
        disk[placeInDisk+i] = data[i];
    }

    return true;
}
