#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

struct p {int x; int y;};
struct LastMove { int from_x; int from_y; int to_x; int to_y; char piece; };

using Board = std::vector<std::vector<char>>;

bool is_en_passant_capture(const Board& board, int from_x, int from_y, int to_x, int to_y, char current_player, const LastMove& last_move);
bool is_square_attacked(const Board& board, int x, int y, char attacker_color);
bool is_in_check(const Board& board, char player);
bool would_leave_king_in_check(const Board& board, int from_x, int from_y, int to_x, int to_y, char current_player, const LastMove& last_move);



bool inside(int x, int y) {
    return x >= 0 && x < 8 && y >= 0 && y < 8;
}

char piece_color(char piece) {
    if (piece == 'e') {
        return ' ';
    }
    return std::islower(static_cast<unsigned char>(piece)) ? 'w' : 'b';
}

bool is_own_piece(char piece, char current_player) {
    return piece != 'e' && piece_color(piece) == current_player;
}

bool is_enemy_piece(char piece, char current_player) {
    return piece != 'e' && piece_color(piece) != ' ' && piece_color(piece) != current_player;
}

bool path_clear(const Board& board, int from_x, int from_y, int to_x, int to_y) {
    int step_x = (to_x > from_x) ? 1 : ((to_x < from_x) ? -1 : 0);
    int step_y = (to_y > from_y) ? 1 : ((to_y < from_y) ? -1 : 0);

    int x = from_x + step_x;
    int y = from_y + step_y;

    while (x != to_x || y != to_y) {
        if (board[x][y] != 'e') {
            return false;
        }
        x += step_x;
        y += step_y;
    }

    return true;
}

bool can_castle(const Board& board, char current_player, int from_x, int from_y, int to_x, int to_y,
                bool king_moved, bool rook_kingside_moved, bool rook_queenside_moved) {
    int row = (current_player == 'w') ? 7 : 0;
    if (from_x != row || from_y != 4) {
        return false;
    }

    if (king_moved) {
        return false;
    }

    char rook = (current_player == 'w') ? 'r' : 'R';
    char enemy_color = (current_player == 'w') ? 'b' : 'w';

    if (to_x != row) {
        return false;
    }

    if (to_y == 6) {
        if (rook_kingside_moved) {
            return false;
        }
        if (board[row][5] != 'e' || board[row][6] != 'e') {
            return false;
        }
        if (board[row][7] != rook) {
            return false;
        }
        if (is_square_attacked(board, row, 4, enemy_color) ||
            is_square_attacked(board, row, 5, enemy_color) ||
            is_square_attacked(board, row, 6, enemy_color)) {
            return false;
        }
        return true;
    }

    if (to_y == 2) {
        if (rook_queenside_moved) {
            return false;
        }
        if (board[row][1] != 'e' || board[row][2] != 'e' || board[row][3] != 'e') {
            return false;
        }
        if (board[row][0] != rook) {
            return false;
        }
        if (is_square_attacked(board, row, 4, enemy_color) ||
            is_square_attacked(board, row, 3, enemy_color) ||
            is_square_attacked(board, row, 2, enemy_color)) {
            return false;
        }
        return true;
    }

    return false;
}

void print_board(const Board& board) {
    std::cout << "  0 1 2 3 4 5 6 7\n";
    for (int row = 0; row < 8; ++row) {
        std::cout << row << " ";
        for (int col = 0; col < 8; ++col) {
            std::cout << board[row][col] << " ";
        }
        std::cout << "\n";
    }
}

void init_board(Board& board) {
    const char black_back_rank[8] = {'R', 'N', 'B', 'Q', 'K', 'B', 'N', 'R'};
    const char white_back_rank[8] = {'r', 'n', 'b', 'q', 'k', 'b', 'n', 'r'};

    for (int col = 0; col < 8; ++col) {
        board[0][col] = black_back_rank[col];
        board[1][col] = 'P';
        board[6][col] = 'p';
        board[7][col] = white_back_rank[col];
    }
}

char choose_promotion_piece(char current_player) {
    bool white = (current_player == 'w');
    while (true) {
        std::cout << "Promote pawn to (q/r/b/n): ";
        std::string choice;
        if (!std::getline(std::cin, choice)) {
            return white ? 'q' : 'Q';
        }
        if (choice.empty()) {
            continue;
        }
        char promo = std::tolower(static_cast<unsigned char>(choice[0]));
        if (promo == 'q' || promo == 'r' || promo == 'b' || promo == 'n') {
            return white ? promo : std::toupper(promo);
        }
        std::cout << "Invalid promotion choice. Enter q, r, b, or n.\n";
    }
}

bool is_legal_move(const Board& board, int from_x, int from_y, int to_x, int to_y, char current_player, const LastMove& last_move,
                   bool king_moved, bool rook_kingside_moved, bool rook_queenside_moved) {
    if (!inside(from_x, from_y) || !inside(to_x, to_y)) {
        return false;
    }

    char piece = board[from_x][from_y];
    if (piece == 'e' || piece_color(piece) != current_player) {
        return false;
    }

    char target = board[to_x][to_y];
    if (is_own_piece(target, current_player)) {
        return false;
    }

    int dx = to_x - from_x;
    int dy = to_y - from_y;
    int abs_dx = std::abs(dx);
    int abs_dy = std::abs(dy);
    bool legal = false;

    switch (std::tolower(static_cast<unsigned char>(piece))) {
        case 'p': {
            int direction = (current_player == 'w') ? -1 : 1;
            if (dy == 0) {
                if (dx == direction && target == 'e') {
                    legal = true;
                }
                if (from_x == (current_player == 'w' ? 6 : 1) && dx == 2 * direction && target == 'e' && board[from_x + direction][from_y] == 'e') {
                    legal = true;
                }
            } else if (abs_dy == 1 && dx == direction) {
                if (is_enemy_piece(target, current_player) || is_en_passant_capture(board, from_x, from_y, to_x, to_y, current_player, last_move)) {
                    legal = true;
                }
            }
            break;
        }
        case 'r':
            if (dx != 0 && dy != 0) {
                return false;
            }
            legal = path_clear(board, from_x, from_y, to_x, to_y);
            break;
        case 'b':
            if (dx == 0 && dy == 0) {
                return false;
            }
            if (abs_dx != abs_dy) {
                return false;
            }
            legal = path_clear(board, from_x, from_y, to_x, to_y);
            break;
        case 'q':
            if (dx == 0 && dy == 0) {
                return false;
            }
            if (dx != 0 && dy != 0 && abs_dx != abs_dy) {
                return false;
            }
            legal = path_clear(board, from_x, from_y, to_x, to_y);
            break;
        case 'n':
            legal = (abs_dx == 2 && abs_dy == 1) || (abs_dx == 1 && abs_dy == 2);
            break;
        case 'k':
            if (abs_dx <= 1 && abs_dy <= 1 && !(abs_dx == 0 && abs_dy == 0)) {
                legal = true;
            } else if (abs_dx == 0 && (dy == 2 || dy == -2)) {
                legal = can_castle(board, current_player, from_x, from_y, to_x, to_y,
                                   king_moved, rook_kingside_moved, rook_queenside_moved);
            }
            break;
        default:
            return false;
    }

    if (!legal) {
        return false;
    }

    if (would_leave_king_in_check(board, from_x, from_y, to_x, to_y, current_player, last_move)) {
        return false;
    }

    return true;
}

bool is_en_passant_capture(const Board& board, int from_x, int from_y, int to_x, int to_y, char current_player, const LastMove& last_move) {
    char piece = board[from_x][from_y];
    if (std::tolower(static_cast<unsigned char>(piece)) != 'p') {
        return false;
    }

    int dx = to_x - from_x;
    int dy = to_y - from_y;
    int direction = (current_player == 'w') ? -1 : 1;

    if (dx != direction || std::abs(dy) != 1) {
        return false;
    }
    if (board[to_x][to_y] != 'e') {
        return false;
    }

    char enemy_pawn = (current_player == 'w') ? 'P' : 'p';
    int captured_row = from_x;
    int captured_col = to_y;
    if (!inside(captured_row, captured_col) || board[captured_row][captured_col] != enemy_pawn) {
        return false;
    }

    return last_move.piece == enemy_pawn &&
           last_move.to_x == captured_row &&
           last_move.to_y == captured_col &&
           std::abs(last_move.to_x - last_move.from_x) == 2;
}

bool is_square_attacked(const Board& board, int x, int y, char attacker_color) {
    char pawn = (attacker_color == 'w') ? 'p' : 'P';
    char knight = (attacker_color == 'w') ? 'n' : 'N';
    char bishop = (attacker_color == 'w') ? 'b' : 'B';
    char rook = (attacker_color == 'w') ? 'r' : 'R';
    char queen = (attacker_color == 'w') ? 'q' : 'Q';
    char king = (attacker_color == 'w') ? 'k' : 'K';

    int pawn_row = (attacker_color == 'w') ? x - 1 : x + 1;
    for (int dy : {-1, 1}) {
        int px = pawn_row;
        int py = y + dy;
        if (inside(px, py) && board[px][py] == pawn) {
            return true;
        }
    }

    const int knight_offsets[8][2] = {{2,1},{2,-1},{-2,1},{-2,-1},{1,2},{1,-2},{-1,2},{-1,-2}};
    for (auto& off : knight_offsets) {
        int nx = x + off[0];
        int ny = y + off[1];
        if (inside(nx, ny) && board[nx][ny] == knight) {
            return true;
        }
    }

    const int straight_offsets[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
    for (auto& off : straight_offsets) {
        int nx = x + off[0];
        int ny = y + off[1];
        int distance = 1;
        while (inside(nx, ny)) {
            char piece = board[nx][ny];
            if (piece != 'e') {
                if (piece == rook || piece == queen || (distance == 1 && piece == king)) {
                    return true;
                }
                break;
            }
            nx += off[0];
            ny += off[1];
            distance++;
        }
    }

    const int diagonal_offsets[4][2] = {{1,1},{1,-1},{-1,1},{-1,-1}};
    for (auto& off : diagonal_offsets) {
        int nx = x + off[0];
        int ny = y + off[1];
        int distance = 1;
        while (inside(nx, ny)) {
            char piece = board[nx][ny];
            if (piece != 'e') {
                if (piece == bishop || piece == queen || (distance == 1 && piece == king)) {
                    return true;
                }
                break;
            }
            nx += off[0];
            ny += off[1];
            distance++;
        }
    }

    return false;
}


bool is_in_check(const Board& board, char player) {
    char king = (player == 'w') ? 'k' : 'K';
    int king_x = -1;
    int king_y = -1;
    for (int x = 0; x < 8; ++x) {
        for (int y = 0; y < 8; ++y) {
            if (board[x][y] == king) {
                king_x = x;
                king_y = y;
                break;
            }
        }
        if (king_x != -1) {
            break;
        }
    }
    if (king_x == -1) {
        return false;
    }

    char attacker = (player == 'w') ? 'b' : 'w';
    return is_square_attacked(board, king_x, king_y, attacker);
}

bool would_leave_king_in_check(const Board& board, int from_x, int from_y, int to_x, int to_y, char current_player, const LastMove& last_move) {
    Board temp = board;
    char piece = temp[from_x][from_y];
    bool en_passant = is_en_passant_capture(temp, from_x, from_y, to_x, to_y, current_player, last_move);
    if (en_passant) {
        temp[from_x][to_y] = 'e';
    }
    temp[to_x][to_y] = piece;
    temp[from_x][from_y] = 'e';
    return is_in_check(temp, current_player);
}

int main() {
    Board board(8, std::vector<char>(8, 'e'));
    p wf[8] = {{7, 0}, {7, 1}, {7, 2}, {7, 3}, {7, 4}, {7, 5}, {7, 6}, {7, 7}};
    p bf[8] = {{0, 0}, {0, 1}, {0, 2}, {0, 3}, {0, 4}, {1, 5}, {0, 6}, {0, 7}}; 
    p wpf[8] = {{6, 0}, {6, 1}, {6, 2}, {6, 3}, {6, 4}, {6, 5}, {6, 6}, {6, 7}};
    p bpf[8] = {{1, 0}, {1, 0}, {1, 0}, {1, 0}, {1, 0}, {1, 0}, {1, 0}, {1, 7}};
    
    init_board(board);

    char current_player = 'w';
    LastMove last_move = {-1, -1, -1, -1, 'e'};
    bool white_king_moved = false;
    bool white_rook_kingside_moved = false;
    bool white_rook_queenside_moved = false;
    bool black_king_moved = false;
    bool black_rook_kingside_moved = false;
    bool black_rook_queenside_moved = false;

    while (true) {
        print_board(board);
        std::cout << "Current player: " << (current_player == 'w' ? "white" : "black") << "\n";
        std::cout << "Enter move as: from_row from_col to_row to_col (or q to quit): ";

        std::string input;
        std::getline(std::cin, input);
        if (input == "q" || input == "Q") {
            break;
        }

        std::istringstream stream(input);
        int from_x, from_y, to_x, to_y;
        if (!(stream >> from_x >> from_y >> to_x >> to_y)) {
            std::cout << "Invalid input. Try again.\n";
            continue;
        }
        
        if (!is_legal_move(board, from_x, from_y, to_x, to_y, current_player, last_move,
                           current_player == 'w' ? white_king_moved : black_king_moved,
                           current_player == 'w' ? white_rook_kingside_moved : black_rook_kingside_moved,
                           current_player == 'w' ? white_rook_queenside_moved : black_rook_queenside_moved)) {
            std::cout << "Illegal move. Try again.\n";
            continue;
        }

        char moved_piece = board[from_x][from_y];
        bool en_passant = is_en_passant_capture(board, from_x, from_y, to_x, to_y, current_player, last_move);
        if (en_passant) {
            board[from_x][to_y] = 'e';
        }

        bool castle_move = (std::tolower(static_cast<unsigned char>(moved_piece)) == 'k' && std::abs(to_y - from_y) == 2);

        board[to_x][to_y] = moved_piece;
        board[from_x][from_y] = 'e';

        if (castle_move) {
            if (moved_piece == 'k') {
                if (to_y == 6) {
                    board[7][5] = 'r';
                    board[7][7] = 'e';
                } else if (to_y == 2) {
                    board[7][3] = 'r';
                    board[7][0] = 'e';
                }
            } else if (moved_piece == 'K') {
                if (to_y == 6) {
                    board[0][5] = 'R';
                    board[0][7] = 'e';
                } else if (to_y == 2) {
                    board[0][3] = 'R';
                    board[0][0] = 'e';
                }
            }
        }

        if (moved_piece == 'p' && to_x == 0) {
            board[to_x][to_y] = choose_promotion_piece(current_player);
        }
        if (moved_piece == 'P' && to_x == 7) {
            board[to_x][to_y] = choose_promotion_piece(current_player);
        }

        if (moved_piece == 'k') {
            white_king_moved = true;
        } else if (moved_piece == 'K') {
            black_king_moved = true;
        } else if (moved_piece == 'r') {
            if (from_x == 7 && from_y == 7) {
                white_rook_kingside_moved = true;
            } else if (from_x == 7 && from_y == 0) {
                white_rook_queenside_moved = true;
            }
        } else if (moved_piece == 'R') {
            if (from_x == 0 && from_y == 7) {
                black_rook_kingside_moved = true;
            } else if (from_x == 0 && from_y == 0) {
                black_rook_queenside_moved = true;
            }
        }

        last_move = {from_x, from_y, to_x, to_y, moved_piece};
        current_player = (current_player == 'w') ? 'b' : 'w';
    }

    return 0;
}
