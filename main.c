
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <assert.h>

typedef uint64_t u64;
typedef uint32_t u32;
typedef uint16_t u16;
typedef uint8_t u8;
typedef float f32;

//
// bitboards contain 15 boards.
// white side 0-5
// black side 6-11
// order is pawn, knight, bishop, rook, queen, king
// white occupancy 12
// black occupancy 13
// total occupancy 14
// NOTE that LSB is A1 (lower left corner) and MSB is H8 (upper right corner)
// 
// state is a packed 16 bit integer
// bit 0: side-to-move (0 = white, 1 = black)
// bit 1-4: castling rights: white first queen then kingside.
// bits: 5-10: enpassant square (0-63)
typedef struct {
    u64 bitboards[15];
    u16 state; // side-to-move, castling rights, enpassant
} Board;


#define WHITE_PAWN 0
#define WHITE_KNIGHT 1
#define WHITE_BISHOP 2
#define WHITE_ROOK 3
#define WHITE_QUEEN 4
#define WHITE_KING 5

#define BLACK_PAWN 6
#define BLACK_KNIGHT 7
#define BLACK_BISHOP 8
#define BLACK_ROOK 9
#define BLACK_QUEEN 10
#define BLACK_KING 11

#define WHITE_OCC 12
#define BLACK_OCC 13
#define TOTAL_OCC 14

#define RANK_1 0x00000000000000FFULL
#define RANK_2 0x000000000000FF00ULL
#define RANK_3 0x0000000000FF0000ULL
#define RANK_4 0x00000000FF000000ULL
#define RANK_5 0x000000FF00000000ULL
#define RANK_6 0x0000FF0000000000ULL
#define RANK_7 0x00FF000000000000ULL
#define RANK_8 0xFF00000000000000ULL

#define FILE_A 0x0101010101010101ULL
#define FILE_B 0x0202020202020202ULL
#define FILE_C 0x0404040404040404ULL
#define FILE_D 0x0808080808080808ULL
#define FILE_E 0x1010101010101010ULL
#define FILE_F 0x2020202020202020ULL
#define FILE_G 0x4040404040404040ULL
#define FILE_H 0x8080808080808080ULL

// for individual board
#define MOVE_UP(b) ((b) << 8)
#define MOVE_DOWN(b) ((b) >> 8)
#define MOVE_RIGHT(b) ((b) << 1)
#define MOVE_LEFT(b) ((b) >> 1)
#define MOVE_UP_LEFT(b) ((b) >> 7)
#define MOVE_UP_RIGHT(b) ((b) >> 9)
#define MOVE_DOWN_LEFT(b) ((b) << 9)
#define MOVE_DOWN_RIGHT(b) ((b) << 7)

#define GET_STATE(b) ((b)->state)
#define SIDE_TO_MOVE(b) (GET_STATE(b) & 0x1)

#define CASTLING_RIGHTS(b) (GET_STATE(b) >> 1 0xF)

#define WHITE_QUEENSIDE_CASTLING(b) (CASTLING_RIGHTS(b) & 0x1)
#define WHITE_KINGSIDE_CASTLING(b) (CASTLING_RIGHTS(b) & 0x2)
#define BLACK_QUEENSIDE_CASTLING(b) (CASTLING_RIGHTS(b) & 0x4)
#define BLACK_KINGSIDE_CASTLING(b) (CASTLING_RIGHTS(b) & 0x8)

#define EP_SQUARE(b) ((GET_STATE(b) >> 5) & 0x7F)
#define HAS_EP(b) (EP_SQUARE(b) < 64)

// Bits 0-5: Source square
// Bits 6-11: Target square
// Bits 12-15 Determines logic to apply when executing the move
typedef u16 Move;

#define GET_MOVE_FROM(m) ((m) & 0x3F)
#define GET_MOVE_TO(m) (((m) >> 6) & 0x3F)
#define GET_MOVE_FLAG(m) ((m) >> 12)

typedef enum {
    QUIET                     = 0x0,
    DOUBLE_PAWN_PUSH          = 0x1,
    KING_CASTLE               = 0x2,
    QUEEN_CASTLE              = 0x3,
    CAPTURE                   = 0x4,
    EP_CAPTURE                = 0x5,
    KNIGHT_PROMOTION          = 0x6,
    BISHOP_PROMOTION          = 0x7,
    ROOK_PROMOTION            = 0x8,
    QUEEN_PROMOTION           = 0x9,
    KNIGHT_PROMOTION_CAPTURE  = 0xA,
    BISHOP_PROMOTION_CAPTURE  = 0xB,
    ROOK_PROMOTION_CAPTURE    = 0xC,
    QUEEN_PROMOTION_CAPTURE   = 0xD
} MoveType;


typedef struct {
    Move* data;
    size_t size;
    size_t capacity;
} MoveList;


MoveList* ml_init() {
    MoveList* l = malloc(sizeof(MoveList));
    l->size = 0;
    l->capacity = 32;
    l->data = calloc(l->capacity, sizeof(Move));

    if (!l->data) {
        fprintf(stderr, "calloc failed"); 
    }

    return l;
}

void ml_expand(MoveList* ml) {
    ml->capacity *= 1.5;

    Move* temp = realloc(ml->data, ml->capacity * sizeof(Move));
    if (!temp) {
        fprintf(stderr, "realloc failed");
    }
    ml->data = temp;
}

void ml_append(MoveList* ml, Move m) {
    if (ml->size + 1 >= ml->capacity) {
        ml_expand(ml);
    }

    ml->data[ml->size++] = m;
}

void ml_clear(MoveList* ml) {
    ml->size = 0;
}


Board* init_board() {
    Board* b = malloc(sizeof(Board));

    if (!b) {
        fprintf(stderr, "malloc failed");
    }

    b->bitboards[0]  = 0x000000000000FF00;
    b->bitboards[1]  = 0x0000000000000042;
    b->bitboards[2]  = 0x0000000000000024;
    b->bitboards[3]  = 0x0000000000000081;
    b->bitboards[4]  = 0x0000000000000008;
    b->bitboards[5]  = 0x0000000000000010;

    b->bitboards[6]  = 0x00FF000000000000;
    b->bitboards[7]  = 0x4200000000000000;
    b->bitboards[8]  = 0x2400000000000000;
    b->bitboards[9]  = 0x8100000000000000;
    b->bitboards[10] = 0x0800000000000000;
    b->bitboards[11] = 0x1000000000000000;

    // white occupancy
    b->bitboards[12] = b->bitboards[0] | b->bitboards[1] | b->bitboards[2] | b->bitboards[3] | b->bitboards[4] | b->bitboards[5];
    // black occupancy
    b->bitboards[13] = b->bitboards[6] | b->bitboards[7] | b->bitboards[8] | b->bitboards[9] | b->bitboards[10] | b->bitboards[11];
    // total occupancy
    b->bitboards[14] = b->bitboards[12] | b->bitboards[13];

    b->state = 30; // white side to move (0), all castling rights available, no enpassant
    
    return b;
}

Move encode_move(u32 source, u32 target, MoveType move_type) {
    Move m = 0;
    m |= (move_type << 12);
    m |= (target << 6);
    m |= source;

    return m;
}

int get_white_pawn_moves(Board* board, MoveList* ml) {
    assert(board);
    assert(ml);

    u64 pawn_source = board->bitboards[WHITE_PAWN];
    u64 white_occupied = board->bitboards[WHITE_OCC];
    u64 black_occupied = board->bitboards[BLACK_OCC];
    u64 occupied = board->bitboards[TOTAL_OCC];

    u64 single_step_target = (pawn_source << 8) & ~occupied;
    u64 double_push_target = (((single_step_target & RANK_3) << 8) & ~occupied);
    u64 left_up_diagonal_target = ((pawn_source & ~FILE_A) << 7) & black_occupied;
    u64 right_up_capture_target = ((pawn_source & ~FILE_H) << 9) & black_occupied;

    u32 source = 0;
    u32 target = 0;
    u32 count = 0;

    while(single_step_target) {
        count++;
        int index = __builtin_ctzll(single_step_target);
        target = index;
        source = index - 8;
        single_step_target &= single_step_target - 1;

        Move m = encode_move(source, target, QUIET);
        ml_append(ml, m);
    }

    while(double_push_target) {
        count++;
        int index = __builtin_ctzll(double_push_target);
        target = index;
        source = index - 16;
        double_push_target &= double_push_target - 1;

        Move m = encode_move(source, target, DOUBLE_PAWN_PUSH);
        ml_append(ml, m);
    }

    while(left_up_diagonal_target) {
        count++;
        int index = __builtin_ctzll(left_up_diagonal_target);
        target = index;
        source = index - 7;
        left_up_diagonal_target &= left_up_diagonal_target - 1;

        Move m = encode_move(source, target, CAPTURE);
        ml_append(ml, m);
    }

    while(right_up_capture_target) {
        count++;
        int index = __builtin_ctzll(right_up_capture_target);
        target = index;
        source = index - 9;
        right_up_capture_target &= right_up_capture_target - 1;

        Move m = encode_move(source, target, CAPTURE);
        ml_append(ml, m);
    }

    return count;
}

u64 get_knight_attacks(u64 knight) {
    u64 attacks = 0; // bitboard

    attacks |= (knight & ~FILE_H) << 17;
    attacks |= (knight & ~FILE_A) << 15;

    attacks |= (knight & ~(FILE_G | FILE_H)) << 10;
    attacks |= (knight & ~(FILE_A | FILE_B)) << 6;

    attacks |= (knight & ~FILE_H) >> 15;
    attacks |= (knight & ~FILE_A) >> 17;

    attacks |= (knight & ~(FILE_G | FILE_H)) >> 6;
    attacks |= (knight & ~(FILE_A | FILE_B)) >> 10;

    return attacks;
}

u32 get_white_knight_moves(Board* board, MoveList* ml) {
    assert(board);
    assert(ml);

    u64 knights_source = board->bitboards[WHITE_KNIGHT];
    u64 black_occupied = board->bitboards[BLACK_OCC];
    u64 occupied = board->bitboards[TOTAL_OCC];

    u32 source = 0;
    u32 target = 0;
    int count = 0;

    while (knights_source) {
        // index of a single knight
        source = __builtin_ctzll(knights_source);
        u64 attacks = get_knight_attacks(0x1ULL << source);

        u64 quiet_moves = attacks & ~occupied;
        u64 capture_moves = attacks & black_occupied;


        while (quiet_moves) {
            count++;
            target = __builtin_ctzll(quiet_moves);
            Move m = encode_move(source, target, QUIET);
            ml_append(ml, m);
            quiet_moves &= (quiet_moves - 1);
        }
        while (capture_moves) {
            count++;
            target = __builtin_ctzll(capture_moves);
            Move m = encode_move(source, target, CAPTURE);
            ml_append(ml, m);
            capture_moves &= (capture_moves - 1);
        }
        knights_source &= (knights_source - 1);
    }

    return count;
}


// returns the number of moves generated
size_t get_moves(Board* board, MoveList* ml) {
    ml_clear(ml);
    size_t moves = 0;

    int side = SIDE_TO_MOVE(board);

    
    if (!side) {
    // white moves
        int wpawn = get_white_pawn_moves(board, ml);
        printf("found %d white pawn moves\n", wpawn);
        int wknight = get_white_knight_moves(board, ml);
        printf("found %d white knight moves\n", wknight);
    } else {

    // black moves
    }

    return ml->size;
}

void print_board(Board* board) {
    char a[] = {'p', 'n', 'b', 'r', 'q', 'k', 'P', 'N', 'B', 'R', 'Q', 'K'};
    
    for (int rank = 7; rank >= 0; rank--) {
        for (int file = 0; file < 8; file++) {
            u64 bit = 1ULL << (8 * rank + file);
            bool pieceFound = false;
            for (int piece = 0; piece < 12; piece++) {
                if (bit & board->bitboards[piece]) {
                    printf("%c ", a[piece]);
                    pieceFound = true;
                    break;
                }
            }
            if (!pieceFound) {
                printf(". ");
            }
        }
        printf("\n");
    }
    printf("\n");
}


int main() {

    Board* board = init_board();
    assert(board);

    MoveList* moves = ml_init();
    int num_moves = get_moves(board, moves); 
    Move m = moves->data[0];

    for (int i = 0; i < moves->size; i++) {
        Move m = moves->data[i];
        int from = GET_MOVE_FROM(m);
        int to = GET_MOVE_TO(m);
        int type = GET_MOVE_FLAG(m);
        printf("found move from index: %d --> %d, type = %d\n", from, to , type);
    }

    printf("number of moves: %d\n",  num_moves);

    print_board(board);

    return 0;
}
