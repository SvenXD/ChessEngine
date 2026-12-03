#include "zobrist.h"
#include <random>

namespace Zobrist{

    /*
    * Arrays to store multiple 64 bit random numbers dependant on the position state
    */
    uint64_t  boardHash[12][64];
    uint64_t  castlingHash[16];
    uint64_t  enPasantHash[8];
    uint64_t  sideToMoveHash;
    bool seedsGenerated = false;

    void generateSeeds(){
        //* Setting up rng

        // TODO: check if use a set seed or a random idk
      //  std::random_device rd;
        std::mt19937_64 rng(1070372); //stockfish uses it

        //* just as knowledge to have, if you create a randomizer and want limites, this the way to ensure the numbers have the same odds of showing up, here its redudant
        //std::uniform_int_distribution<uint64_t>dist(0, std::numeric_limits<uint64_t>::max());
        
        for(int i = 0; i < 12; i++){
            for(int j = 0; j < 64; j++){
                boardHash[i][j] = rng();
            }
        }

        sideToMoveHash = rng();

        for(int i = 0; i < 16; i++){
            castlingHash[i] = rng();
        }

        for(int i = 0; i < 8; i++){
            enPasantHash[i] = rng();
        }
        seedsGenerated = true;
    }

    /**
     * @brief Generates the hash key for the position
     *
     * Using the details of the position such as piece positions, castling rights, en passant etc
     * to generate an unique an pseudo random key to avoid collisions
     *
     * @param pos The position of the board
     * @return Returns the key in 64 bits
     */
    uint64_t createHash(const Position& pos){
        if (!seedsGenerated) {
            generateSeeds();
        }

        uint64_t hash = 0;

        //* First generating for the position of each piece
        for(int i = 0; i < 12; i++){
            Bitboard b = pos.pieces[i];

            while(b){
                Square sq = pop_lsb(b);
                hash ^= boardHash[i][sq];
            }
        }

        //* Hash of moving side, since it will only be appleid to 1 side, it we will have 2 distinct numberas

        if(pos.side_to_move == BLACK){
            hash ^= sideToMoveHash;
        }

        // * Since its we generate onl 4 bits
        hash ^= castlingHash[pos.castling_rights];

        if(pos.ep_square != -1){
            hash ^= enPasantHash[pos.ep_square%8];
        }

        return hash;

    }

}