#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>

struct Position {
    int x;
    int y;
};

struct GameState {
    std::vector<Position> white_cord_pawn;
    std::vector<Position> black_cord_pawn;
    std::vector<Position> white_where;
    std::vector<Position> black_where;
} st;

char current_move_color = 'n';

void print_board(const std::vector<std::vector<char>>& board) {
    for (const auto &row : board) {
        for (char cell : row) {
            std::cout << cell << " ";
        }
        std::cout << "\n";
    }
}

bool isBetween(int a, int b, int c) {
    return c > std::min(a, b) && c < std::max(a, b);
}

bool check_illegal_move(std::vector<std::vector<char>>& board, int from_x, int from_y, int target_x, int target_y, int figure_type) {
    std::vector<char> black_figures = {'R', 'K', 'B', 'Q', 'A', 'B', 'K', 'R', 'P'};
    std::vector<char> white_figures = {'r', 'k', 'b', 'q', 'a', 'b', 'k', 'r', 'p'};
    
    char tar = board[from_x][from_y];

    bool is_white = std::any_of(white_figures.begin(), white_figures.end(), [tar](char f) { return f == tar; });
    bool is_black = std::any_of(black_figures.begin(), black_figures.end(), [tar](char f) { return f == tar; });
    
    if (is_white) current_move_color = 'w';
    else if (is_black) current_move_color = 'b';
    else return true; 
    
    int check_x = std::abs(target_x - from_x);
    int check_y = std::abs(target_y - from_y);
    
    if (target_x < 0 || target_x > 7 || target_y < 0 || target_y > 7) return true;

    if (tar == 'p' || tar == 'P') {
        if (current_move_color == 'w') {
            if (from_x == 6 && check_x == 2 && from_y == target_y) {
                if (board[from_x - 1][from_y] != 'e' || board[target_x][target_y] != 'e') return true;
                return false; 
            }
            if (check_x == 1 && from_y == target_y && board[target_x][target_y] == 'e') return false; 
            if (check_x == 1 && check_y == 1 && board[target_x][target_y] != 'e') return false; 
            return true;
        } else {
            if (from_x == 1 && check_x == 2 && from_y == target_y) {
                if (board[from_x + 1][from_y] != 'e' || board[target_x][target_y] != 'e') return true;
                return false;
            }
            if (check_x == 1 && from_y == target_y && board[target_x][target_y] == 'e') return false;
            if (check_x == 1 && check_y == 1 && board[target_x][target_y] != 'e') return false;
            return true;
        }
    }
    
    if (figure_type == 0 || figure_type == 2 || figure_type == 3) {
        int step_x = (target_x > from_x) ? 1 : ((target_x < from_x) ? -1 : 0);
        int step_y = (target_y > from_y) ? 1 : ((target_y < from_y) ? -1 : 0);
        
        int curr_x = from_x + step_x;
        int curr_y = from_y + step_y;
        
        while (curr_x != target_x || curr_y != target_y) {
            if (board[curr_x][curr_y] != 'e') {
                return true;   
            }
            curr_x += step_x;
            curr_y += step_y;
        }
    }
    
    switch (figure_type) {
        case 0: 
            if (check_x * check_y != 0) return true;
            break;
        case 2: 
            if (check_x != check_y) return true;
            break;
        case 3: 
            if (check_x != check_y && check_x * check_y != 0) return true;
            break;
        case 1: 
            if (check_x * check_y != 2) return true;
            break;
        case 4:
            if (check_x > 1 || check_y > 1) return true;
            break;
    }
    
    char destination_piece = board[target_x][target_y];
    if (destination_piece != 'e') {
        bool dest_is_white = std::any_of(white_figures.begin(), white_figures.end(), [destination_piece](char f) { return f == destination_piece; });
        if (current_move_color == 'w' && dest_is_white) return true;
        if (current_move_color == 'b' && !dest_is_white) return true;
    }

    bool check_black = (current_move_color == 'b');
    int king_idx = 4; 

    const auto& my_where = check_black ? st.black_where : st.white_where;
    const auto& enemy_where = check_black ? st.white_where : st.black_where;
    const auto& enemy_pawns = check_black ? st.white_cord_pawn : st.black_cord_pawn;

    if (my_where.size() > (size_t)king_idx) {
        int kx = my_where[king_idx].x; 
        int ky = my_where[king_idx].y;

        for (size_t i = 0; i < enemy_where.size(); ++i) {
            int ex = enemy_where[i].x;
            int ey = enemy_where[i].y;
            if (ex < 0 || ey < 0) continue; 
            
            char enemy_char = board[ex][ey];
            bool on_same_line = false;
            bool is_diagonal = false;

            if (ex == kx || ey == ky) {
                on_same_line = true; 
            } else if (std::abs(ex - kx) == std::abs(ey - ky)) {
                on_same_line = true; 
                is_diagonal = true;
            }

            if (!on_same_line) continue; 

            char r_type = check_black ? 'r' : 'R';
            char q_type = check_black ? 'q' : 'Q';
            char b_type = check_black ? 'b' : 'B';

            if (!is_diagonal && (enemy_char != r_type && enemy_char != q_type)) continue;
            if (is_diagonal && (enemy_char != b_type && enemy_char != q_type)) continue;

            int blocking_pieces_count = 0;

            for (size_t j = 0; j < my_where.size(); ++j) {
                int my_x = my_where[j].x;
                int my_y = my_where[j].y;

                if (my_x == kx && my_y == ky) continue; 
                if (my_x < 0 || my_y < 0) continue;     

                bool between_x = isBetween(kx, ex, my_x) || (kx == ex && my_x == kx);
                bool between_y = isBetween(ky, ey, my_y) || (ky == ey && my_y == ky);

                if (between_x && between_y) {
                    if (is_diagonal) {
                        if (std::abs(my_x - kx) == std::abs(my_y - ky)) {
                            blocking_pieces_count++;
                        }
                    } else {
                        blocking_pieces_count++;
                    }
                }
            }

            if (blocking_pieces_count == 0) {
                return true; 
            }
            if (blocking_pieces_count == 1) {
                continue; 
            }
        }

        char target_knight = check_black ? 'k' : 'K';
        int knightMoves = { {-2,-1}, {-2,1}, {-1,-2}, {-1,2}, {1,-2}, {1,2}, {2,-1}, {2,1} };
        for (int i = 0; i < 8; ++i) {
            int nx = kx + knightMoves[i];
            int ny = ky + knightMoves[i];
            if (nx >= 0 && nx < 8 && ny >= 0 && ny < 8) {
                if (board[nx][ny] == target_knight) return true; 
            }
        }

        char target_pawn = check_black ? 'p' : 'P';
        int pawn_row_offset = check_black ? 1 : -1; 

        for (size_t i = 0; i < enemy_pawns.size(); ++i) {
            int px = enemy_pawns[i].x;
            int py = enemy_pawns[i].y;
            if (px < 0 || py < 0) continue; 
            
            if (px == kx + pawn_row_offset && std::abs(py - ky) == 1) {
                if (board[px][py] == target_pawn) return true;
            }
        }
    }
    
    return false; 
}

void special_movement(std::vector<std::vector<char>>& board, int target_x, int target_y) {
    if (current_move_color == 'w' && target_x == 7 && target_y == 6) {
        if (board[7][5] == 'e' && board[7][6] == 'e' && board[7][7] == 'r') {
            board[7][6] = 'a'; 
            board[7][5] = 'r'; 
            board[7][4] = 'e'; 
            board[7][7] = 'e'; 
            std::cout << "Рокировка выполнена!\n";            
        } else if (board[7][3] == 'e' && board[7][2] == 'e' && board[7][1] == 'e' && board[7][0] == 'r') {
            board[7][2] = 'a'; 
            board[7][3] = 'r'; 
            board[7][4] = 'e'; 
            board[7][0] = 'e'; 
            std::cout << "Рокировка выполнена!\n";            
        }    
    }
    if (current_move_color == 'b' && target_x == 0 && target_y == 6) {
        if (board[0][5] == 'e' && board[0][6] == 'e' && board[0][7] == 'R') {
            board[0][6] = 'A'; 
            board[0][5] = 'R'; 
            board[0][4] = 'e'; 
            board[0][7] = 'e'; 
            std::cout << "Рокировка выполнена!\n";            
        } else if (board[0][3] == 'e' && board[0][2] == 'e' && board[0][1] == 'e' && board[0][0] == 'R') {
            board[0][2] = 'A'; 
            board[0][3] = 'R'; 
            board[0][4] = 'e'; 
            board[0][0] = 'e'; 
            std::cout << "Рокировка выполнена!\n";            
        }    
    }

    if (current_move_color == 'w') {
        if (board[4][from_y] == 'p' && target_x == 4 && (target_y == from_y + 1 || target_y == from_y - 1) && board[5][target_y] != 'e') {
            board[5][target_y] = 'p';         
        }
    }
    else if (current_move_color == 'b') {
        if (board[3][from_y] == 'P' && target_x == 3 && (target_y == from_y + 1 || target_y == from_y - 1) && board[2][target_y] != 'e') {
            board[2][target_y] = 'P';         
        }
    }

    if (current_move_color == 'w') {
        if (board[from_y][from_x] == board[6][from_y] && board[6][6] == 'p') {
        string pick;
        std::cout << "Выберите фигуру для превращения (Q, R, B, N): ";
        std::cin >> pick;
        if (pick == "Q") {
            board[6][from_y] = 'q';
        } else if (pick == "R") {
            board[6][from_y] = 'r';
        } else if (pick == "B") {
            board[6][from_y] = 'b';
        } else if (pick == "N") {
            board[6][from_y] = 'k';
        } else {
            std::cout << "Неверный выбор. Фигура не будет превращена.\n";
        }
    }
    if (current_move_color == 'b') {
        if (board[from_y][from_x] == board[1][from_y] && board[1][6] == 'P') {
        string pick;
        std::cout << "Выберите фигуру для превращения (Q, R, B, N): ";
        std::cin >> pick;
        if (pick == "Q") {
            board[1][from_y] = 'Q';
        } else if (pick == "R") {
            board[1][from_y] = 'R';
        } else if (pick == "B") {
            board[1][from_y] = 'B';
        } else if (pick == "N") {
            board[1][from_y] = 'K';
        } else {
            std::cout << "Неверный выбор. Фигура не будет превращена.\n";
        }
    }
}  


int main() {
    char black[8] = {'R', 'K', 'B', 'Q', 'A', 'B', 'K', 'R'};
    char white[8] = {'r', 'k', 'b', 'q', 'a', 'b', 'k', 'r'};
    
    std::vector<std::vector<char>> board(8, std::vector<char>(8, 'e'));

    for (int i = 0; i < 8; i++) { 
        board[1][i] = 'P'; 
        board[6][i] = 'p'; 
        board[0][i] = black[i]; 
        board[7][i] = white[i];
    }

    st.white_cord_pawn = {{6, 0}, {6, 1}, {6, 2}, {6, 3}, {6, 4}, {6, 5}, {6, 6}, {6, 7}};
    st.black_cord_pawn = {{1, 0}, {1, 1}, {1, 2}, {1, 3}, {1, 4}, {1, 5}, {1, 6}, {1, 7}};
    st.white_where = {{7, 0}, {7, 1}, {7, 2}, {7, 3}, {7, 4}, {7, 5}, {7, 6}, {7, 7}};
    st.black_where = {{0, 0}, {0, 1}, {0, 2}, {0, 3}, {0, 4}, {0, 5}, {0, 6}, {0, 7}};

    print_board(board);
    return 0;
}
