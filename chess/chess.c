#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/uaccess.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/random.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Sasha Mikhailova");
MODULE_DESCRIPTION("Simple Chess Game");

char* white_board[8][8] = {
    {"BRR", "BN", "BB", "BQ", "BK", "BB", "BN", "BR"},
    {"BP", "BP", "BP", "BP", "BP", "BP", "BP", "BP"},
    {"**", "**", "**", "**", "**", "**", "**", "**"},
    {"**", "**", "**", "**", "**", "**", "**", "**"},
    {"**", "**", "**", "**", "**", "**", "**", "**"},
    {"**", "**", "**", "**", "**", "**", "**", "**"},
    {"WP", "WP", "WP", "WP", "WP", "WP", "WP", "WP"},
    {"WR", "WN", "WB", "WQ", "WK", "WB", "WN", "WR"}
};

char* reset_white_board[8][8] = {
    {"BR", "BN", "BB", "BQ", "BK", "BB", "BN", "BR"},
    {"BP", "BP", "BP", "BP", "BP", "BP", "BP", "BP"},
    {"**", "**", "**", "**", "**", "**", "**", "**"},
    {"**", "**", "**", "**", "**", "**", "**", "**"},
    {"**", "**", "**", "**", "**", "**", "**", "**"},
    {"**", "**", "**", "**", "**", "**", "**", "**"},
    {"WP", "WP", "WP", "WP", "WP", "WP", "WP", "WP"},
    {"WR", "WN", "WB", "WQ", "WK", "WB", "WN", "WR"}
};

char* black_board[8][8] = {
    {"WRR", "WN", "WB", "WQ", "WK", "WB", "WN", "WR"},
    {"WP", "WP", "WP", "WP", "WP", "WP", "WP", "WP"},
    {"**", "**", "**", "**", "**", "**", "**", "**"},
    {"**", "**", "**", "**", "**", "**", "**", "**"},
    {"**", "**", "**", "**", "**", "**", "**", "**"},
    {"**", "**", "**", "**", "**", "**", "**", "**"},
    {"BP", "BP", "BP", "BP", "BP", "BP", "BP", "BP"},
    {"BR", "BN", "BB", "BQ", "BK", "BB", "BN", "BR"}
};

char* reset_black_board[8][8] = {
    {"WR", "WN", "WB", "WQ", "WK", "WB", "WN", "WR"},
    {"WP", "WP", "WP", "WP", "WP", "WP", "WP", "WP"},
    {"**", "**", "**", "**", "**", "**", "**", "**"},
    {"**", "**", "**", "**", "**", "**", "**", "**"},
    {"**", "**", "**", "**", "**", "**", "**", "**"},
    {"**", "**", "**", "**", "**", "**", "**", "**"},
    {"BP", "BP", "BP", "BP", "BP", "BP", "BP", "BP"},
    {"BR", "BN", "BB", "BQ", "BK", "BB", "BN", "BR"}
};


static char resp_buff[4096];
static char *arg = NULL;
static int chosen_color; // black: 0, white: 1
static int ongoing_game = 0; // no game: 0, game in progress: 1
static int whose_move = 0; // user:0, cpu:1 CHANGE BACK TO ZERO LATER
//static int check = 0;

// Function prototypes (implement these functions with game logic)
static int chess_open(struct inode *inode, struct file *file);
static int chess_release(struct inode *inode, struct file *file);
static ssize_t chess_write(struct file *filp, const char __user *buffer, size_t count, loff_t *f_pos);
static ssize_t chess_read(struct file *filp, char __user *buffer, size_t count, loff_t *f_pos);

// helper functions
static int handle_comm(const char *comm);
static void setup_game(void);
static void display_board(void);
static void cpu_move(void);
static int user_move(char * move_comm);
//static int black_check(char * board[8][8]);
//static int white_check(char * board[8][8]);
/*
static int black_check(char * board[8][8]) {
    int i, j;
    int v_flag = 0;
    int h_flag = 0;
    int flag = 0;

    // Find the white king's position
    int king_rank, king_file;
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 8; j++) {
            if (strcmp(board[i][j], "BK") == 0) {
                king_rank = i;
                king_file = j;
                break;
            }
        }
    }
    // PAWN
    if ((chosen_color == 1) && ((strcmp(board[king_rank - 1][king_file - 1], "WP") == 0) || (strcmp(board[king_rank - 1][king_file + 1], "WP") == 0))){
        return 1;
    } else if ((chosen_color == 0) && ((strcmp(board[king_rank + 1][king_file - 1], "WP") == 0) || (strcmp(board[king_rank + 1][king_file + 1], "WP") == 0))){
        return 1;
    }    

    // KNIGHT 
    if  ((strcmp(board[king_rank - 2][king_file - 1], "WN") == 0) || (strcmp(board[king_rank - 2][king_file + 1], "WN") == 0) || (strcmp(board[king_rank - 1][king_file + 2], "WN") == 0)
        || (strcmp(board[king_rank + 1][king_file + 2], "WN") == 0) || (strcmp(board[king_rank + 2][king_file + 1], "WN") == 0) || (strcmp(board[king_rank + 2][king_file - 1], "WN") == 0) 
        || (strcmp(board[king_rank + 1][king_file - 2], "WN") == 0) || (strcmp(board[king_rank - 1][king_file - 2], "WN") == 0)){
        return 1;
    } 

    // ROOK
    for (i = 0; i < 8; i++) {
        if (strcmp(board[i][king_file], "WR") == 0) {
            v_flag = 1;
        }
        if (strcmp(board[king_rank][i], "WR") == 0) {
            h_flag = 1;
        }
        if (v_flag == 1){
            if(i > king_rank){
                for (j = i - 1; j > king_rank; j--) {
                    if(strcmp(board[j][king_file], "**") != 0){
                        v_flag = 0;
                        break;
                    }
                }
                // nothing is in the way
                if(v_flag == 1){
                    return 1;
                }
            }else{
                for (j = i + 1; j < king_rank; j++) {
                    if(strcmp(board[j][king_file], "**") != 0){
                        v_flag = 0;
                        break;
                    }
                }
                // nothing is in the way
                if(v_flag == 1){
                    return 1;
                }
            }
        }
        if (h_flag == 1){
            if(i > king_file){
                for (j = i - 1; j > king_file; j--) {
                    if(strcmp(board[king_rank][j], "**") != 0){
                        v_flag = 0;
                        break;
                    }
                }
                // nothing is in the way
                if(v_flag == 1){
                    return 1;
                }
            }else{
                for (j = i + 1; j < king_file; j++) {
                    if(strcmp(board[king_rank][j], "**") != 0){
                        v_flag = 0;
                        break;
                    }
                }
                // nothing is in the way
                if(v_flag == 1){
                    return 1;
                }
            }
        }
    }

    // BISHOP
    // Check if the path between squares is clear (diagonally)
    // Check if the move is diagonal (same difference between rank and file in both squares)
    for (i = king_rank - 1, j = king_file - 1; ((i >= 0) && (j >= 0)); i--, j--){
        if (strcmp(board[i][j], "WB") == 0){
            flag = 1;
        }
        if ((flag == 1) && (strcmp(board[i][j], "**") != 0)){
            flag = 0;
        }
    }
    if (flag == 1){
        return 1;
    }

    for (i = king_rank + 1, j = king_file + 1; ((i <= 7) && (j <= 7)); i++, j++){
        if (strcmp(board[i][j], "WB") == 0){
            flag = 1;
        }
        if ((flag == 1) && (strcmp(board[i][j], "**") != 0)){
            flag = 0;
        }
    }
    if (flag == 1){
        return 1;
    }

    for (i = king_rank + 1, j = king_file - 1; ((i <= 7) && (j >= 0)); i++, j--){
        if (strcmp(board[i][j], "WB") == 0){
            flag = 1;
        }
        if ((flag == 1) && (strcmp(board[i][j], "**") != 0)){
            flag = 0;
        }
    }
    if (flag == 1){
        return 1;
    }

    for (i = king_rank - 1, j = king_file + 1; ((i >= 0) && (j <= 7)); i--, j++){
        if (strcmp(board[i][j], "WB") == 0){
            flag = 1;
        }
        if ((flag == 1) && (strcmp(board[i][j], "**") != 0)){
            flag = 0;
        }
    }
    if (flag == 1){
        return 1;
    }

    // QUEEN
    for (i = 0; i < 8; i++) {
        if (strcmp(board[i][king_file], "WQ") == 0) {
            v_flag = 1;
        }
        if (strcmp(board[king_rank][i], "WQ") == 0) {
            h_flag = 1;
        }
        if (v_flag == 1){
            if(i > king_rank){
                for (j = i - 1; j > king_rank; j--) {
                    if(strcmp(board[j][king_file], "**") != 0){
                        v_flag = 0;
                        break;
                    }
                }
                // nothing is in the way
                if(v_flag == 1){
                    return 1;
                }
            }else{
                for (j = i + 1; j < king_rank; j++) {
                    if(strcmp(board[j][king_file], "**") != 0){
                        v_flag = 0;
                        break;
                    }
                }
                // nothing is in the way
                if(v_flag == 1){
                    return 1;
                }
            }
        }
        if (h_flag == 1){
            if(i > king_file){
                for (j = i - 1; j > king_file; j--) {
                    if(strcmp(board[king_rank][j], "**") != 0){
                        v_flag = 0;
                        break;
                    }
                }
                // nothing is in the way
                if(v_flag == 1){
                    return 1;
                }
            }else{
                for (j = i + 1; j < king_file; j++) {
                    if(strcmp(board[king_rank][j], "**") != 0){
                        v_flag = 0;
                        break;
                    }
                }
                // nothing is in the way
                if(v_flag == 1){
                    return 1;
                }
            }
        }
    }

    for (i = king_rank - 1, j = king_file - 1; ((i >= 0) && (j >= 0)); i--, j--){
        if (strcmp(board[i][j], "WQ") == 0){
            flag = 1;
        }
        if ((flag == 1) && (strcmp(board[i][j], "**") != 0)){
            flag = 0;
        }
    }
    if (flag == 1){
        return 1;
    }

    for (i = king_rank + 1, j = king_file + 1; ((i <= 7) && (j <= 7)); i++, j++){
        if (strcmp(board[i][j], "WQ") == 0){
            flag = 1;
        }
        if ((flag == 1) && (strcmp(board[i][j], "**") != 0)){
            flag = 0;
        }
    }
    if (flag == 1){
        return 1;
    }

    for (i = king_rank + 1, j = king_file - 1; ((i <= 7) && (j >= 0)); i++, j--){
        if (strcmp(board[i][j], "WQ") == 0){
            flag = 1;
        }
        if ((flag == 1) && (strcmp(board[i][j], "**") != 0)){
            flag = 0;
        }
    }
    if (flag == 1){
        return 1;
    }

    for (i = king_rank - 1, j = king_file + 1; ((i >= 0) && (j <= 7)); i--, j++){
        if (strcmp(board[i][j], "WQ") == 0){
            flag = 1;
        }
        if ((flag == 1) && (strcmp(board[i][j], "**") != 0)){
            flag = 0;
        }
    }
    if (flag == 1){
        return 1;
    }


    // No check found 
    return 0;
}

static int white_check(char * board[8][8]) {
    int i, j;
    int v_flag = 0;
    int h_flag = 0;
    int flag = 0;

    // Find the white king's position
    int king_rank, king_file;
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 8; j++) {
            if (strcmp(board[i][j], "WK") == 0) {
                king_rank = i;
                king_file = j;
                break;
            }
        }
    }
    // PAWN
    if ((chosen_color == 1) && ((strcmp(board[king_rank - 1][king_file - 1], "BP") == 0) || (strcmp(board[king_rank - 1][king_file + 1], "BP") == 0))){
        return 1;
    } else if ((chosen_color == 0) && ((strcmp(board[king_rank + 1][king_file - 1], "BP") == 0) || (strcmp(board[king_rank + 1][king_file + 1], "BP") == 0))){
        return 1;
    }    

    // KNIGHT 
    if  ((strcmp(board[king_rank - 2][king_file - 1], "BN") == 0) || (strcmp(board[king_rank - 2][king_file + 1], "BN") == 0) || (strcmp(board[king_rank - 1][king_file + 2], "BN") == 0)
        || (strcmp(board[king_rank + 1][king_file + 2], "BN") == 0) || (strcmp(board[king_rank + 2][king_file + 1], "BN") == 0) || (strcmp(board[king_rank + 2][king_file - 1], "BN") == 0) 
        || (strcmp(board[king_rank + 1][king_file - 2], "BN") == 0) || (strcmp(board[king_rank - 1][king_file - 2], "BN") == 0)){
        return 1;
    } 

    // ROOK
    for (i = 0; i < 8; i++) {
        if (strcmp(board[i][king_file], "BR") == 0) {
            v_flag = 1;
        }
        if (strcmp(board[king_rank][i], "BR") == 0) {
            h_flag = 1;
        }
        if (v_flag == 1){
            if(i > king_rank){
                for (j = i - 1; j > king_rank; j--) {
                    if(strcmp(board[j][king_file], "**") != 0){
                        v_flag = 0;
                        break;
                    }
                }
                // nothing is in the way
                if(v_flag == 1){
                    return 1;
                }
            }else{
                for (j = i + 1; j < king_rank; j++) {
                    if(strcmp(board[j][king_file], "**") != 0){
                        v_flag = 0;
                        break;
                    }
                }
                // nothing is in the way
                if(v_flag == 1){
                    return 1;
                }
            }
        }
        if (h_flag == 1){
            if(i > king_file){
                for (j = i - 1; j > king_file; j--) {
                    if(strcmp(board[king_rank][j], "**") != 0){
                        v_flag = 0;
                        break;
                    }
                }
                // nothing is in the way
                if(v_flag == 1){
                    return 1;
                }
            }else{
                for (j = i + 1; j < king_file; j++) {
                    if(strcmp(board[king_rank][j], "**") != 0){
                        v_flag = 0;
                        break;
                    }
                }
                // nothing is in the way
                if(v_flag == 1){
                    return 1;
                }
            }
        }
    }

    // BISHOP
    // Check if the path between squares is clear (diagonally)
    // Check if the move is diagonal (same difference between rank and file in both squares)
    for (i = king_rank - 1, j = king_file - 1; ((i >= 0) && (j >= 0)); i--, j--){
        if (strcmp(board[i][j], "BB") == 0){
            flag = 1;
        }
        if ((flag == 1) && (strcmp(board[i][j], "**") != 0)){
            flag = 0;
        }
    }
    if (flag == 1){
        return 1;
    }

    for (i = king_rank + 1, j = king_file + 1; ((i <= 7) && (j <= 7)); i++, j++){
        if (strcmp(board[i][j], "BB") == 0){
            flag = 1;
        }
        if ((flag == 1) && (strcmp(board[i][j], "**") != 0)){
            flag = 0;
        }
    }
    if (flag == 1){
        return 1;
    }

    for (i = king_rank + 1, j = king_file - 1; ((i <= 7) && (j >= 0)); i++, j--){
        if (strcmp(board[i][j], "BB") == 0){
            flag = 1;
        }
        if ((flag == 1) && (strcmp(board[i][j], "**") != 0)){
            flag = 0;
        }
    }
    if (flag == 1){
        return 1;
    }

    for (i = king_rank - 1, j = king_file + 1; ((i >= 0) && (j <= 7)); i--, j++){
        if (strcmp(board[i][j], "BB") == 0){
            flag = 1;
        }
        if ((flag == 1) && (strcmp(board[i][j], "**") != 0)){
            flag = 0;
        }
    }
    if (flag == 1){
        return 1;
    }

    // QUEEN
    for (i = 0; i < 8; i++) {
        if (strcmp(board[i][king_file], "BQ") == 0) {
            v_flag = 1;
        }
        if (strcmp(board[king_rank][i], "BQ") == 0) {
            h_flag = 1;
        }
        if (v_flag == 1){
            if(i > king_rank){
                for (j = i - 1; j > king_rank; j--) {
                    if(strcmp(board[j][king_file], "**") != 0){
                        v_flag = 0;
                        break;
                    }
                }
                // nothing is in the way
                if(v_flag == 1){
                    return 1;
                }
            }else{
                for (j = i + 1; j < king_rank; j++) {
                    if(strcmp(board[j][king_file], "**") != 0){
                        v_flag = 0;
                        break;
                    }
                }
                // nothing is in the way
                if(v_flag == 1){
                    return 1;
                }
            }
        }
        if (h_flag == 1){
            if(i > king_file){
                for (j = i - 1; j > king_file; j--) {
                    if(strcmp(board[king_rank][j], "**") != 0){
                        v_flag = 0;
                        break;
                    }
                }
                // nothing is in the way
                if(v_flag == 1){
                    return 1;
                }
            }else{
                for (j = i + 1; j < king_file; j++) {
                    if(strcmp(board[king_rank][j], "**") != 0){
                        v_flag = 0;
                        break;
                    }
                }
                // nothing is in the way
                if(v_flag == 1){
                    return 1;
                }
            }
        }
    }

    for (i = king_rank - 1, j = king_file - 1; ((i >= 0) && (j >= 0)); i--, j--){
        if (strcmp(board[i][j], "BQ") == 0){
            flag = 1;
        }
        if ((flag == 1) && (strcmp(board[i][j], "**") != 0)){
            flag = 0;
        }
    }
    if (flag == 1){
        return 1;
    }

    for (i = king_rank + 1, j = king_file + 1; ((i <= 7) && (j <= 7)); i++, j++){
        if (strcmp(board[i][j], "BQ") == 0){
            flag = 1;
        }
        if ((flag == 1) && (strcmp(board[i][j], "**") != 0)){
            flag = 0;
        }
    }
    if (flag == 1){
        return 1;
    }

    for (i = king_rank + 1, j = king_file - 1; ((i <= 7) && (j >= 0)); i++, j--){
        if (strcmp(board[i][j], "BQ") == 0){
            flag = 1;
        }
        if ((flag == 1) && (strcmp(board[i][j], "**") != 0)){
            flag = 0;
        }
    }
    if (flag == 1){
        return 1;
    }

    for (i = king_rank - 1, j = king_file + 1; ((i >= 0) && (j <= 7)); i--, j++){
        if (strcmp(board[i][j], "BQ") == 0){
            flag = 1;
        }
        if ((flag == 1) && (strcmp(board[i][j], "**") != 0)){
            flag = 0;
        }
    }
    if (flag == 1){
        return 1;
    }


    // No check found 
    return 0;
}
*/

static int user_move(char * move_comm){
    int rank, file, rank2, file2;
    int i = 0;
    int rank_diff, file_diff;
    int rank_step, file_step;

    // get rid of newline chararcter
    move_comm[strcspn(move_comm, "\n")] = '\0';

    // verifies its correct length
    if ((strlen(move_comm) != 7) && (strlen(move_comm) != 10) && (strlen(move_comm) != 13)){
        strncpy(resp_buff, "INVFMT\n", sizeof(resp_buff) - 1);
        printk("command wrong length: %ld \n", strlen(move_comm));
        return -EINVAL;
    }

    // validate that the movement is within range of board
    // check file: if 3 and 7 and numbers
    // check rank: is it is between a and h
    if (move_comm[3] < '1' || move_comm[3] > '8' || move_comm[6] < '1' || move_comm[6] > '8'){
        strncpy(resp_buff, "INVFMT\n", sizeof(resp_buff) - 1);
        printk("rank is not within range\n");
        return -EINVAL;
    } 

    // check rank: is it is between a and h
    if (move_comm[2] < 'a' || move_comm[2] > 'h' || move_comm[5] < 'a' || move_comm[5] > 'h'){
        strncpy(resp_buff, "INVFMT\n", sizeof(resp_buff) - 1);
        printk("rank is not within range\n");
        return -EINVAL;
    } 

    // check for hyphen
    if (move_comm[4] != '-'){
        strncpy(resp_buff, "INVFMT\n", sizeof(resp_buff) - 1);
        printk("wrong format, no hyphen\n");
        return -EINVAL;
    }

    // checks promotions and captures
    if ((strlen(move_comm) == 10) && ((move_comm[7] != 'x') && (move_comm[7] != 'y'))){
        strncpy(resp_buff, "INVFMT\n", sizeof(resp_buff) - 1);
        printk("wrong format either x or y\n");
        return -EINVAL;

    } else if ((strlen(move_comm) == 13) && ((move_comm[7] != 'x') || (move_comm[10] != 'y'))){
        strncpy(resp_buff, "INVFMT\n", sizeof(resp_buff) - 1);
        printk("wrong format either x or y or wrong order\n");
        return -EINVAL;
    }

    // ACTUAL GAMEPLAY
    // white board user is white
    if(chosen_color == 1){  
        printk("user chose white\n");
        if (move_comm[0] != 'W'){
            strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
            printk("You cannot use opponent's pieces\n");
            return -EINVAL;
        }

        // checks that its a valid piece that will be moved
        if ((move_comm[1] != 'B') && (move_comm[1] != 'R') && (move_comm[1] != 'Q') && (move_comm[1] != 'N') && (move_comm[1] != 'P') && (move_comm[1] != 'K')){
            strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
            printk("Invalid piece\n");
            return -EINVAL;
        }

        // checks that captures the right color
        if ((strlen(move_comm) == 10) && (move_comm[7] == 'x') && (move_comm[8] != 'B')){
            strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
            printk("cant capture\n");
            return -EINVAL;

        // checks that promotes to right color
        } else if ((strlen(move_comm) == 10) && (move_comm[7] == 'y') && (move_comm[8] != 'W')){
            strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
            printk("cant promote\n");
            return -EINVAL;

        // checks that promote and capture is right color
        } else if ((strlen(move_comm) == 13) && ((move_comm[8] != 'B') || (move_comm[11] != 'W'))){
            strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
            printk("wrong format wrong color\n");
            return -EINVAL;
        }

        // checks that capture captures valid pieces
        if ((strlen(move_comm) == 10) && (move_comm[7] == 'x')){
            if ((move_comm[9] != 'B') && (move_comm[9] != 'R') && (move_comm[9] != 'Q') && (move_comm[9] != 'N') && (move_comm[9] != 'P') && (move_comm[9] != 'K')){
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("cant capture\n");
                return -EINVAL;
            }
        // checks that promote promotes to valid pieces
        } else if ((strlen(move_comm) == 10) && (move_comm[7] == 'y')) {
            if (move_comm[1] != 'P'){
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("cant promote because not a pawn\n");
                return -EINVAL;
            }
            if ((move_comm[9] != 'B') && (move_comm[9] != 'R') && (move_comm[9] != 'Q') && (move_comm[9] != 'N')){
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("cant promote\n");
                return -EINVAL;
            }
        // checks that promote and capture are valid pieces   
        } else if (strlen(move_comm) == 13){
            if (move_comm[1] != 'P'){
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("cant promote because not a pawn\n");
                return -EINVAL;
            }
            if ((move_comm[9] != 'B') && (move_comm[9] != 'R') && (move_comm[9] != 'Q') && (move_comm[9] != 'N') && (move_comm[9] != 'P') && (move_comm[9] != 'K')){
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("cant capture\n");
                return -EINVAL;
            }
            if ((move_comm[12] != 'B') && (move_comm[12] != 'R') && (move_comm[12] != 'Q') && (move_comm[12] != 'N')){
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("cant promote\n");
                return -EINVAL;
            }
        }

        // NOW MOVING CHESS PIECES AND CHECKING VALIDITY OF MOVES
        // PAWN
        if (move_comm[1] == 'P'){
            printk("PAWN\n");
            // forward 2 spaces for first move
            if ((strlen(move_comm) == 7) && (move_comm[3] == '2') && (move_comm[6] == '4') && (move_comm[2] == move_comm[5])){
                rank = 6;
                file = move_comm[2] - 97;
                // check that piece is there
                if (strcmp(white_board[rank][file], "WP") != 0){
                    strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                    printk("piece isn't there\n");
                    return -EINVAL;
                }
                
                // check that there are no obstructions
                if ((strcmp(white_board[rank - 1][file], "**") == 0) && (strcmp(white_board[rank - 2][file], "**") == 0)){
                    white_board[rank - 2][file] = "WP";
                    white_board[rank][file] = "**";
                } 
            }
            // forward 1 spot
            if ((move_comm[2] == move_comm[5]) && ((move_comm[6] - move_comm[3]) == 1)){
                rank = (move_comm[3] - 48 - 8) * -1;
                file = move_comm[2] - 97;

                if (strlen(move_comm) == 13){
                    strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                    printk("wrong length\n");
                    return -EINVAL;
                }

                // check that piece is there
                if (strcmp(white_board[rank][file], "WP") != 0){
                    strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                    printk("piece isn't there\n");
                    return -EINVAL;
                }
                
                // check that there are no obstructions   
                if((rank == 1) && (strlen(move_comm) == 10) && (strcmp(white_board[rank - 1][file], "**") == 0)){
                    white_board[rank - 1][file] = "W" + move_comm[9];
                    white_board[rank][file] = "**";
                } else if ((rank != 1) && (strcmp(white_board[rank - 1][file], "**") == 0)){
                    white_board[rank - 1][file] = "WP";
                    white_board[rank][file] = "**";
                } else {
                    strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                    printk("piece isn't there\n");
                    return -EINVAL;
                } 
            }
            // attack
            if ((((move_comm[2] - move_comm[5]) == -1) || ((move_comm[2] - move_comm[5]) == 1)) && ((move_comm[6] - move_comm[3]) == 1)){
                rank = (move_comm[3] - 48 - 8) * -1;
                file = move_comm[2] - 97;
                if (strlen(move_comm) == 7){
                    strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                    printk("wrong length\n");
                    return -EINVAL;
                }

                // check that piece is there
                if (strcmp(white_board[rank][file], "WP") != 0){
                    strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                    printk("piece isn't there\n");
                    return -EINVAL;
                }

                // check if piece to be captured is there
                rank = (move_comm[6] - 48 - 8) * -1;
                file = move_comm[5] - 97;
                if (white_board[rank][file][1] != move_comm[9]){
                    strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                    printk("opponent piece isn't there \n");
                    return -EINVAL;
                } else {
                    if(rank == 0){
                        if (strlen(move_comm) == 13){
                            if (move_comm[12] == 'B'){
                                white_board[rank][file] = "WB";
                            } else if (move_comm[12] == 'Q'){
                                white_board[rank][file] = "WQ";
                            } else if (move_comm[12] == 'R'){
                                white_board[rank][file] = "WR";
                            } else if (move_comm[12] == 'N'){
                                white_board[rank][file] = "WN";
                            } else {
                                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                                printk("not long enough\n");
                                return -EINVAL;
                            }              
                        } else {
                            strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                            printk("not long enough\n");
                            return -EINVAL;
                        }
                    } else{
                         white_board[rank][file] = "WP";
                    }
                    rank = (move_comm[3] - 48 - 8) * -1;
                    file = move_comm[2] - 97;
                    white_board[rank][file] = "**";
                }
            }
        }
        // ROOK
        else if (move_comm[1] == 'R'){
            rank = (move_comm[3] - 48 - 8) * -1;
            file = move_comm[2] - 97;
            rank2 = (move_comm[6] - 48 - 8) * -1;
            file2 = move_comm[5] - 97;

            if (strcmp(white_board[rank][file], "WR") != 0){
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("piece isn't there\n");
                return -EINVAL;
            }

            if (((rank == rank2) && (file != file2)) || ((rank != rank2) && (file == file2))){
                if (rank == rank2){
                    if (file < file2){
                        for (i = file; i <= file2; i++){
                            if (strcmp(white_board[rank][i], "**") != 0){
                                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                                printk("illegal rook move\n");
                                return -EINVAL;
                            }
                        }
                    } else {
                        for (i = file2; i <= file; i++){
                            if (strcmp(white_board[rank][i], "**") != 0){
                                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                                printk("illegal rook move\n");
                                return -EINVAL;
                            }
                        }
                    }
                } else {
                     if (rank < rank2){
                        for (i = rank; i <= rank2; i++){
                            printk("%d", i);
                            if (strcmp(white_board[i][file], "**") != 0){
                                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                                printk("illegal rook move\n");
                                return -EINVAL;
                            }
                        }
                    } else {
                        for (i = rank2; i <= rank; i++){
                            printk("%d", i);
                            if (strcmp(white_board[i][file], "**") != 0){
                                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                                printk("illegal rook move\n");
                                return -EINVAL;
                            }
                        }
                    }
                }
                white_board[rank2][file2] = "WR";
                white_board[rank][file] = "**";
            } else {
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("illegal rook move\n");
                return -EINVAL;
            }
        }
        // BISHOP
        else if (move_comm[1] == 'B'){
            rank = (move_comm[3] - 48 - 8) * -1;
            file = move_comm[2] - 97;
            rank2 = (move_comm[6] - 48 - 8) * -1;
            file2 = move_comm[5] - 97;

            // Check if the piece on the starting square is a white bishop
            if (strcmp(white_board[rank][file], "WB") != 0) {
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("piece isn't there\n");
                return -EINVAL;
            }

            // Check if the move is diagonal (same difference between rank and file in both squares)
            rank_diff = abs(rank - rank2);
            file_diff = abs(file - file2);
            if (rank_diff != file_diff) {
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("illegal bishop move\n");
                return -EINVAL;
            }

            // Check if the path between squares is clear (diagonally)
            rank_step = (rank < rank2) ? 1 : -1;
            file_step = (file < file2) ? 1 : -1;
            for (i = 1; i <= rank_diff; i++) {
                int check_rank = rank + rank_step * i;
                int check_file = file + file_step * i;
                if ((strcmp(white_board[check_rank][check_file], "**") != 0) && (white_board[check_rank][check_file][0] == 'W')) {
                    strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                    printk("illegal bishop move\n");
                    return -EINVAL;
                }
            }

            // Move the bishop and update the board
            white_board[rank2][file2] = "WB";
            white_board[rank][file] = "**";
        }
        // KNIGHT
        else if (move_comm[1] == 'N') {
            rank = (move_comm[3] - 48 - 8) * -1;
            file = move_comm[2] - 97;
            rank2 = (move_comm[6] - 48 - 8) * -1;
            file2 = move_comm[5] - 97;

            // Check if the piece on the starting square is a white knight
            if (strcmp(white_board[rank][file], "WN") != 0) {
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("piece isn't there\n");
                return -EINVAL;
            }

            // Check for valid knight movement (two squares in one direction and one square perpendicular)
            rank_diff = abs(rank - rank2);
            file_diff = abs(file - file2);
            if (!((rank_diff == 2 && file_diff == 1) || (rank_diff == 1 && file_diff == 2))) {
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("illegal knight move\n");
                return -EINVAL;
            }

            // Knight can jump over pieces, so no need to check path

            // Check if the ending square is occupied by a black piece (capture allowed)
            if (white_board[rank2][file2][0] == 'B') {
                // Capture allowed, move the knight and update the board
                white_board[rank2][file2] = "WN";
                white_board[rank][file] = "**";
            } else if (white_board[rank2][file2][0] == 'W') {
                // Trying to capture own piece, illegal move
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("illegal knight move - capturing own piece\n");
                return -EINVAL;
            } else {
                // Move allowed (landing on empty square)
                white_board[rank2][file2] = "WN";
                white_board[rank][file] = "**";
            }
        }
        // QUEEN
        else if (move_comm[1] == 'Q') {
            rank = (move_comm[3] - 48 - 8) * -1;
            file = move_comm[2] - 97;
            rank2 = (move_comm[6] - 48 - 8) * -1;
            file2 = move_comm[5] - 97;

            // Check if the piece on the starting square is a white queen
            if (strcmp(white_board[rank][file], "WQ") != 0) {
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("piece isn't there\n");
                return -EINVAL;
            }

            // Check for valid rook or bishop movement
            if (!((rank == rank2 && file != file2) || (rank != rank2 && file == file2)) &&
                !(abs(rank - rank2) == abs(file - file2))) {
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("illegal queen move\n");
                return -EINVAL;
            }

            if (rank == rank2) {
                file_step = (file < file2) ? 1 : -1;
                for (i = 1; i < abs(file - file2); i++) { 
                int check_rank = rank; 
                int check_file = file + file_step * i;
                // Check if the square is occupied and not empty or by the same color piece
                if (strcmp(white_board[check_rank][check_file], "**") != 0 && white_board[check_rank][check_file][0] != 'W') {
                    strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                    printk("illegal queen move - piece in the way\n");
                    return -EINVAL;
                }
                }
            } else if (abs(rank - rank2) == abs(file - file2)) {
                rank_step = (rank < rank2) ? 1 : -1;
                file_step = (file < file2) ? 1 : -1;
                for (i = 1; i < abs(rank - rank2); i++) {
                    int check_rank = rank + rank_step * i;
                    int check_file = file + file_step * i;
                    if (strcmp(white_board[check_rank][check_file], "**") != 0 && white_board[check_rank][check_file][0] != 'W') {
                        strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                        printk("Illegal queen move - piece in the way\n");
                        return -EINVAL;
                    }
                }
            } else {
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("illegal queen move\n");
                return -EINVAL;
            }

            // Check if the ending square is occupied (capture allowed)
            if (white_board[rank2][file2][0] == 'B') {
                // Capture allowed, move the queen and update the board
                white_board[rank2][file2] = "WQ";
                white_board[rank][file] = "**";
            } else if (white_board[rank2][file2][0] == 'W') {
                // Trying to capture own piece, illegal move
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("illegal queen move - capturing own piece\n");
                return -EINVAL;
            } else {
                // Move allowed (landing on empty square)
                white_board[rank2][file2] = "WQ";
                white_board[rank][file] = "**";
            }
        }
        // KING
        else if (move_comm[1] == 'K') {
            rank = (move_comm[3] - 48 - 8) * -1;
            file = move_comm[2] - 97;
            rank2 = (move_comm[6] - 48 - 8) * -1;
            file2 = move_comm[5] - 97;

            // Check if the piece on the starting square is a white king
            if (strcmp(white_board[rank][file], "WK") != 0) {
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("piece isn't there\n");
                return -EINVAL;
            }

            // Check for valid king movement (one square in any direction)
            if (abs(rank - rank2) > 1 || abs(file - file2) > 1) {
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("illegal king move\n");
                return -EINVAL;
            }

            // Check if the destination square is within the board boundaries
            if (rank2 >= 0 && rank2 < 8 && file2 >= 0 && file2 < 8) {
                // Check if the ending square is occupied by a black piece (capture allowed)
                if (white_board[rank2][file2][0] == 'B') {
                    // Capture allowed, move the king and update the board
                    white_board[rank2][file2] = "WK";
                    white_board[rank][file] = "**";
                } else if (white_board[rank2][file2][0] == 'W') {
                    // Trying to capture own piece, illegal move
                    strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                    printk("illegal king move - capturing own piece\n");
                    return -EINVAL;
                } else {
                    // Move allowed (landing on empty square)
                    white_board[rank2][file2] = "WK";
                    white_board[rank][file] = "**";
                }
            } else {
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("king move outside board\n");
                return -EINVAL;
            }
        }


        
    // black board user is black    
    }else if(chosen_color == 0){
        printk("user chose black\n");
        if (move_comm[0] != 'B'){
            strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
            printk("You cannot use opponent's pieces\n");
            return -EINVAL;

        }
    
        // checks that its a valid piece that will be moved
        if ((move_comm[1] != 'B') && (move_comm[1] != 'R') && (move_comm[1] != 'Q') && (move_comm[1] != 'N') && (move_comm[1] != 'P') && (move_comm[1] != 'K')){
            strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
            printk("Invalid piece\n");
            return -EINVAL;
        }

        // checks that captures the right color
        if ((strlen(move_comm) == 10) && (move_comm[7] == 'x') && (move_comm[8] != 'W')){
            strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
            printk("cant capture\n");
            return -EINVAL;

        // checks that promotes to right color
        } else if ((strlen(move_comm) == 10) && (move_comm[7] == 'y') && (move_comm[8] != 'B')){
            strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
            printk("cant promote\n");
            return -EINVAL;

        // checks that promote and capture is right color
        } else if ((strlen(move_comm) == 13) && ((move_comm[8] != 'W') || (move_comm[11] != 'B'))){
            strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
            printk("wrong format wrong color\n");
            return -EINVAL;
        }

        
        // checks that capture captures valid pieces
        if ((strlen(move_comm) == 10) && (move_comm[7] == 'x')){
            if ((move_comm[9] != 'B') && (move_comm[9] != 'R') && (move_comm[9] != 'Q') && (move_comm[9] != 'N') && (move_comm[9] != 'P') && (move_comm[9] != 'K')){
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("cant capture\n");
                return -EINVAL;
            }
        // checks that promote promotes to valid pieces
        } else if ((strlen(move_comm) == 10) && (move_comm[7] == 'y')) {
            printk("or here\n");
            if (move_comm[1] != 'P'){
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("cant promote because not a pawn\n");
                return -EINVAL;
            }
            if ((move_comm[9] != 'B') && (move_comm[9] != 'R') && (move_comm[9] != 'Q') && (move_comm[9] != 'N')){
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("cant promote\n");
                return -EINVAL;
            }
        // checks that promote and capture are valid pieces   
        } else if (strlen(move_comm) == 13){
            printk("here\n");
            if (move_comm[1] != 'P'){
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("cant promote because not a pawn\n");
                return -EINVAL;
            }
            if ((move_comm[9] != 'B') && (move_comm[9] != 'R') && (move_comm[9] != 'Q') && (move_comm[9] != 'N') && (move_comm[9] != 'P') && (move_comm[9] != 'K')){
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("cant capture\n");
                return -EINVAL;
            }
            if ((move_comm[12] != 'B') && (move_comm[12] != 'R') && (move_comm[12] != 'Q') && (move_comm[12] != 'N')){
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("cant promote\n");
                return -EINVAL;
            }
        }

        if (move_comm[1] == 'P'){
            // forward 2 spaces for first move
            if ((strlen(move_comm) == 7) && (move_comm[3] == '2') && (move_comm[6] == '4') && (move_comm[2] == move_comm[5])){
                rank = 6;
                file = move_comm[2] - 97;
                // check that piece is there
                if (strcmp(black_board[rank][file], "BP") != 0){
                    strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                    printk("piece isn't there\n");
                    return -EINVAL;
                }
                
                // check that there are no obstructions
                if ((strcmp(black_board[rank - 1][file], "**") == 0) && (strcmp(black_board[rank - 2][file], "**") == 0)){
                    black_board[rank - 2][file] = "BP";
                    black_board[rank][file] = "**";
                } 
            }
            // forward 1 spot
            if ((move_comm[2] == move_comm[5]) && ((move_comm[6] - move_comm[3]) == 1)){
                rank = (move_comm[3] - 48 - 8) * -1;
                file = move_comm[2] - 97;

                if (strlen(move_comm) == 13){
                    strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                    printk("wrong length\n");
                    return -EINVAL;
                }

                // check that piece is there
                if (strcmp(black_board[rank][file], "BP") != 0){
                    strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                    printk("piece isn't there\n");
                    return -EINVAL;
                }
                
                // check that there are no obstructions   
                if((rank == 1) && (strlen(move_comm) == 10) && (strcmp(black_board[rank - 1][file], "**") == 0)){
                    black_board[rank - 1][file] = "B" + move_comm[9];
                    black_board[rank][file] = "**";
                } else if ((rank != 1) && (strcmp(black_board[rank - 1][file], "**") == 0)){
                    black_board[rank - 1][file] = "BP";
                    black_board[rank][file] = "**";
                } else {
                    strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                    printk("piece isn't there\n");
                    return -EINVAL;
                } 
            }
            // attack
            if ((((move_comm[2] - move_comm[5]) == -1) || ((move_comm[2] - move_comm[5]) == 1)) && ((move_comm[6] - move_comm[3]) == 1)){
                rank = (move_comm[3] - 48 - 8) * -1;
                file = move_comm[2] - 97;
                if (strlen(move_comm) == 7){
                    strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                    printk("wrong length\n");
                    return -EINVAL;
                }

                // check that piece is there
                if (strcmp(black_board[rank][file], "BP") != 0){
                    strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                    printk("piece isn't there\n");
                    return -EINVAL;
                }

                // check if piece to be captured is there
                rank = (move_comm[6] - 48 - 8) * -1;
                file = move_comm[5] - 97;
                if (black_board[rank][file][1] != move_comm[9]){
                    strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                    printk("opponent piece isn't there \n");
                    return -EINVAL;
                } else {
                    if(rank == 0){
                        if (strlen(move_comm) == 13){
                            if (move_comm[12] == 'B'){
                                black_board[rank][file] = "BB";
                            } else if (move_comm[12] == 'Q'){
                                black_board[rank][file] = "BQ";
                            } else if (move_comm[12] == 'R'){
                                black_board[rank][file] = "BR";
                            } else if (move_comm[12] == 'N'){
                                black_board[rank][file] = "BN";
                            } else {
                                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                                printk("not long enough\n");
                                return -EINVAL;
                            }              
                        } else {
                            strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                            printk("not long enough\n");
                            return -EINVAL;
                        }
                    } else{
                         black_board[rank][file] = "BP";
                    }
                    rank = (move_comm[3] - 48 - 8) * -1;
                    file = move_comm[2] - 97;
                    black_board[rank][file] = "**";
                }
            }
        }
        // ROOK
        else if (move_comm[1] == 'R'){
            rank = (move_comm[3] - 48 - 8) * -1;
            file = move_comm[2] - 97;
            rank2 = (move_comm[6] - 48 - 8) * -1;
            file2 = move_comm[5] - 97;

            if (strcmp(black_board[rank][file], "BR") != 0){
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("piece isn't there\n");
                return -EINVAL;
            }

            if (((rank == rank2) && (file != file2)) || ((rank != rank2) && (file == file2))){
                if (rank == rank2){
                    if (file < file2){
                        for (i = file; i <= file2; i++){
                            if (strcmp(black_board[rank][i], "**") != 0){
                                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                                printk("illegal rook move\n");
                                return -EINVAL;
                            }
                        }
                    } else {
                        for (i = file2; i <= file; i++){
                            if (strcmp(black_board[rank][i], "**") != 0){
                                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                                printk("illegal rook move\n");
                                return -EINVAL;
                            }
                        }
                    }
                } else {
                     if (rank < rank2){
                        for (i = rank; i <= rank2; i++){
                            if (strcmp(black_board[i][file], "**") != 0){
                                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                                printk("illegal rook move\n");
                                return -EINVAL;
                            }
                        }
                    } else {
                        for (i = rank2; i <= rank; i++){
                            if (strcmp(black_board[i][file], "**") != 0){
                                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                                printk("illegal rook move\n");
                                return -EINVAL;
                            }
                        }
                    }
                }
                black_board[rank2][file2] = "WR";
                black_board[rank][file] = "**";
            } else {
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("illegal rook move\n");
                return -EINVAL;
            }
        }
        // BISHOP
        else if (move_comm[1] == 'B'){
            rank = (move_comm[3] - 48 - 8) * -1;
            file = move_comm[2] - 97;
            rank2 = (move_comm[6] - 48 - 8) * -1;
            file2 = move_comm[5] - 97;

            // Check if the piece on the starting square is a white bishop
            if (strcmp(black_board[rank][file], "BB") != 0) {
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("piece isn't there\n");
                return -EINVAL;
            }

            // Check if the move is diagonal (same difference between rank and file in both squares)
            rank_diff = abs(rank - rank2);
            file_diff = abs(file - file2);
            if (rank_diff != file_diff) {
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("illegal bishop move\n");
                return -EINVAL;
            }

            // Check if the path between squares is clear (diagonally)
            rank_step = (rank < rank2) ? 1 : -1;
            file_step = (file < file2) ? 1 : -1;
            for (i = 1; i <= rank_diff; i++) {
                int check_rank = rank + rank_step * i;
                int check_file = file + file_step * i;
                if ((strcmp(black_board[check_rank][check_file], "**") != 0) && (black_board[check_rank][check_file][0] == 'B')) {
                    strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                    printk("illegal bishop move\n");
                    return -EINVAL;
                }
            }

            // Move the bishop and update the board
            black_board[rank2][file2] = "BB";
            black_board[rank][file] = "**";
        }
        // KNIGHT
        else if (move_comm[1] == 'N') {
            rank = (move_comm[3] - 48 - 8) * -1;
            file = move_comm[2] - 97;
            rank2 = (move_comm[6] - 48 - 8) * -1;
            file2 = move_comm[5] - 97;

            // Check if the piece on the starting square is a white knight
            if (strcmp(black_board[rank][file], "BN") != 0) {
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("piece isn't there\n");
                return -EINVAL;
            }

            // Check for valid knight movement (two squares in one direction and one square perpendicular)
            rank_diff = abs(rank - rank2);
            file_diff = abs(file - file2);
            if (!((rank_diff == 2 && file_diff == 1) || (rank_diff == 1 && file_diff == 2))) {
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("illegal knight move\n");
                return -EINVAL;
            }

            // Knight can jump over pieces, so no need to check path

            // Check if the ending square is occupied by a black piece (capture allowed)
            if (black_board[rank2][file2][0] == 'W') {
                // Capture allowed, move the knight and update the board
                black_board[rank2][file2] = "BN";
                black_board[rank][file] = "**";
            } else if (black_board[rank2][file2][0] == 'B') {
                // Trying to capture own piece, illegal move
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("illegal knight move - capturing own piece\n");
                return -EINVAL;
            } else {
                // Move allowed (landing on empty square)
                black_board[rank2][file2] = "BN";
                black_board[rank][file] = "**";
            }
        }
        // QUEEN
        else if (move_comm[1] == 'Q') {
            rank = (move_comm[3] - 48 - 8) * -1;
            file = move_comm[2] - 97;
            rank2 = (move_comm[6] - 48 - 8) * -1;
            file2 = move_comm[5] - 97;

            // Check if the piece on the starting square is a white queen
            if (strcmp(black_board[rank][file], "BQ") != 0) {
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("piece isn't there\n");
                return -EINVAL;
            }

            // Check for valid rook or bishop movement
            if (!((rank == rank2 && file != file2) || (rank != rank2 && file == file2)) &&
                !(abs(rank - rank2) == abs(file - file2))) {
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("illegal queen move\n");
                return -EINVAL;
            }

            if (rank == rank2) {
                file_step = (file < file2) ? 1 : -1;
                for (i = 1; i < abs(file - file2); i++) { 
                int check_rank = rank; 
                int check_file = file + file_step * i;
                // Check if the square is occupied and not empty or by the same color piece
                if (strcmp(black_board[check_rank][check_file], "**") != 0 && black_board[check_rank][check_file][0] != 'B') {
                    strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                    printk("illegal queen move - piece in the way\n");
                    return -EINVAL;
                }
                }
            } else if (abs(rank - rank2) == abs(file - file2)) {
                rank_step = (rank < rank2) ? 1 : -1;
                file_step = (file < file2) ? 1 : -1;
                for (i = 1; i < abs(rank - rank2); i++) {
                    int check_rank = rank + rank_step * i;
                    int check_file = file + file_step * i;
                    if (strcmp(black_board[check_rank][check_file], "**") != 0 && black_board[check_rank][check_file][0] != 'B') {
                        strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                        printk("Illegal queen move - piece in the way\n");
                        return -EINVAL;
                    }
                }
            } else {
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("illegal queen move\n");
                return -EINVAL;
            }

            // Check if the ending square is occupied (capture allowed)
            if (black_board[rank2][file2][0] == 'W') {
                // Capture allowed, move the queen and update the board
                black_board[rank2][file2] = "BQ";
                black_board[rank][file] = "**";
            } else if (black_board[rank2][file2][0] == 'B') {
                // Trying to capture own piece, illegal move
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("illegal queen move - capturing own piece\n");
                return -EINVAL;
            } else {
                // Move allowed (landing on empty square)
                black_board[rank2][file2] = "BQ";
                black_board[rank][file] = "**";
            }
        }
        // KING
        else if (move_comm[1] == 'K') {
            rank = (move_comm[3] - 48 - 8) * -1;
            file = move_comm[2] - 97;
            rank2 = (move_comm[6] - 48 - 8) * -1;
            file2 = move_comm[5] - 97;

            // Check if the piece on the starting square is a white king
            if (strcmp(black_board[rank][file], "BK") != 0) {
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("piece isn't there\n");
                return -EINVAL;
            }

            // Check for valid king movement (one square in any direction)
            if (abs(rank - rank2) > 1 || abs(file - file2) > 1) {
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("illegal king move\n");
                return -EINVAL;
            }

            // Check if the destination square is within the board boundaries
            if (rank2 >= 0 && rank2 < 8 && file2 >= 0 && file2 < 8) {
                // Check if the ending square is occupied by a black piece (capture allowed)
                if (black_board[rank2][file2][0] == 'W') {
                    // Capture allowed, move the king and update the board
                    black_board[rank2][file2] = "BK";
                    black_board[rank][file] = "**";
                } else if (black_board[rank2][file2][0] == 'B') {
                    // Trying to capture own piece, illegal move
                    strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                    printk("illegal king move - capturing own piece\n");
                    return -EINVAL;
                } else {
                    // Move allowed (landing on empty square)
                    black_board[rank2][file2] = "BK";
                    black_board[rank][file] = "**";
                }
            } else {
                strncpy(resp_buff, "ILLMOVE\n", sizeof(resp_buff) - 1);
                printk("king move outside board\n");
                return -EINVAL;
            }
        }

    }
    strncpy(resp_buff, "OK\n", sizeof(resp_buff) - 1);
    return 0;
}

static void cpu_move(void){
    int from_rank, from_file;
    int found_pawn = 0;
    int found_move = 0;
    unsigned long rand_num = get_random_u32();
    int range = 8;
    int option;

    printk("MOVING CPU\n");

    // black board white cpu
    if (chosen_color == 0){
         while (!found_move){
            rand_num = get_random_u32();
            from_rank = (rand_num % range);
            rand_num = get_random_u32();
            from_file = (rand_num % range);
            if ((from_rank >= 0 || from_rank <= 7 ) && (from_file >= 0 || from_file <= 7 )){
                if (strncmp(black_board[from_rank][from_file], "W", 1) == 0){
                    found_pawn = 1;
                } 
            }
            rand_num = get_random_u32();

            if (found_pawn){
                rand_num = get_random_u32();
                // king
                if (strcmp(black_board[from_rank][from_file], "WK") == 0){
                    printk("KING!\n");
                    option = (rand_num % 8 + 1);
                    // 8 cases
                    switch (option) {
                        // diagonal up left
                        case 1:
                            if (from_file == 0){
                                break;
                            }
                            if(from_rank == 0){
                                break;
                            }
                            if (strncmp(black_board[from_rank - 1][from_file - 1], "B", 1) == 0){
                                black_board[from_rank - 1][from_file - 1] = "WK";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank - 1][from_file - 1], "*", 1) == 0){
                                black_board[from_rank - 1][from_file - 1] = "WK";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // left
                        case 2:
                            if (from_file == 0){
                                break;
                            }
                            if (strncmp(black_board[from_rank][from_file - 1], "B", 1) == 0){
                                black_board[from_rank][from_file - 1] = "WK";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank][from_file - 1], "*", 1) == 0){
                                black_board[from_rank][from_file - 1] = "WK";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // diagonal down left
                        case 3:
                            if (from_file == 0){
                                break;
                            }
                            if(from_rank == 7){
                                break;
                            }
                            if (strncmp(black_board[from_rank + 1][from_file - 1], "B", 1) == 0){
                                black_board[from_rank + 1][from_file - 1] = "WK";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank + 1][from_file - 1], "*", 1) == 0){
                                black_board[from_rank + 1][from_file - 1] = "WK";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // up
                        case 4:
                            if(from_rank == 0){
                                break;
                            }
                            if (strncmp(black_board[from_rank - 1][from_file], "B", 1) == 0){
                                black_board[from_rank - 1][from_file] = "WK";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank - 1][from_file], "*", 1) == 0){
                                black_board[from_rank - 1][from_file] = "WK";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // down right
                        case 5:
                            if (from_file == 7){
                                break;
                            }
                            if(from_rank == 7){
                                break;
                            }
                            if (strncmp(black_board[from_rank + 1][from_file + 1], "B", 1) == 0){
                                black_board[from_rank + 1][from_file + 1] = "WK";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank + 1][from_file + 1], "*", 1) == 0){
                                black_board[from_rank + 1][from_file + 1] = "WK";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // diagonal left up
                        case 6:
                            if (from_file == 7){
                                break;
                            }
                            if(from_rank == 0){
                                break;
                            }
                            if (strncmp(black_board[from_rank - 1][from_file + 1], "B", 1) == 0){
                                black_board[from_rank - 1][from_file + 1] = "WK";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank - 1][from_file + 1], "*", 1) == 0){
                                black_board[from_rank - 1][from_file + 1] = "WK";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // right    
                        case 7:
                            if (from_file == 7){
                                break;
                            }
                            if (strncmp(black_board[from_rank][from_file + 1], "B", 1) == 0){
                                black_board[from_rank][from_file + 1] = "WK";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank][from_file + 1], "*", 1) == 0){
                                black_board[from_rank][from_file + 1] = "WK";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // down
                        case 8:
                            if(from_rank == 7){
                                break;
                            }
                            if (strncmp(black_board[from_rank + 1][from_file], "B", 1) == 0){
                                black_board[from_rank + 1][from_file] = "WK";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank + 1][from_file], "*", 1) == 0){
                                black_board[from_rank + 1][from_file] = "WK";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                    }

                }
                // queen
                else if (strcmp(black_board[from_rank][from_file], "WQ") == 0){
                    printk("QUEEN!\n");
                    option = (rand_num % 8 + 1);
                    // 8 cases
                    switch (option) {
                        // diagonal up left
                        case 1:
                            if (from_file == 0){
                                break;
                            }
                            if(from_rank == 0){
                                break;
                            }
                            if (strncmp(black_board[from_rank - 1][from_file - 1], "B", 1) == 0){
                                black_board[from_rank - 1][from_file - 1] = "WQ";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank - 1][from_file - 1], "*", 1) == 0){
                                black_board[from_rank - 1][from_file - 1] = "WQ";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // left
                        case 2:
                            if (from_file == 0){
                                break;
                            }
                            if (strncmp(black_board[from_rank][from_file - 1], "B", 1) == 0){
                                black_board[from_rank][from_file - 1] = "WQ";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank][from_file - 1], "*", 1) == 0){
                                black_board[from_rank][from_file - 1] = "WQ";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // diagonal down left
                        case 3:
                            if (from_file == 0){
                                break;
                            }
                            if(from_rank == 7){
                                break;
                            }
                            if (strncmp(black_board[from_rank + 1][from_file - 1], "B", 1) == 0){
                                black_board[from_rank + 1][from_file - 1] = "WQ";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank + 1][from_file - 1], "*", 1) == 0){
                                black_board[from_rank + 1][from_file - 1] = "WQ";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // up
                        case 4:
                            if(from_rank == 0){
                                break;
                            }
                            if (strncmp(black_board[from_rank - 1][from_file], "B", 1) == 0){
                                black_board[from_rank - 1][from_file] = "WQ";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank - 1][from_file], "*", 1) == 0){
                                black_board[from_rank - 1][from_file] = "WQ";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // down right
                        case 5:
                            if (from_file == 7){
                                break;
                            }
                            if(from_rank == 7){
                                break;
                            }
                            if (strncmp(black_board[from_rank + 1][from_file + 1], "B", 1) == 0){
                                black_board[from_rank + 1][from_file + 1] = "WQ";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank + 1][from_file + 1], "*", 1) == 0){
                                black_board[from_rank + 1][from_file + 1] = "WQ";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // diagonal left up
                        case 6:
                            if (from_file == 7){
                                break;
                            }
                            if(from_rank == 0){
                                break;
                            }
                            if (strncmp(black_board[from_rank - 1][from_file + 1], "B", 1) == 0){
                                black_board[from_rank - 1][from_file + 1] = "WQ";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank - 1][from_file + 1], "*", 1) == 0){
                                black_board[from_rank - 1][from_file + 1] = "WQ";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // right    
                        case 7:
                            if (from_file == 7){
                                break;
                            }
                            if (strncmp(black_board[from_rank][from_file + 1], "B", 1) == 0){
                                black_board[from_rank][from_file + 1] = "WQ";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank][from_file + 1], "*", 1) == 0){
                                black_board[from_rank][from_file + 1] = "WQ";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // down
                        case 8:
                            if(from_rank == 7){
                                break;
                            }
                            if (strncmp(black_board[from_rank + 1][from_file], "B", 1) == 0){
                                black_board[from_rank + 1][from_file] = "WQ";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank + 1][from_file], "*", 1) == 0){
                                black_board[from_rank + 1][from_file] = "WQ";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                    }

                }
                // rook
                else if (strcmp(black_board[from_rank][from_file], "WR") == 0){
                    printk("ROOK!\n");

                    option = (rand_num % 4 + 1);
                    // 8 cases
                    switch (option) {
                        // left
                        case 1:
                            if (from_file == 0){
                                break;
                            }
                            if (strncmp(black_board[from_rank][from_file - 1], "B", 1) == 0){
                                printk("case 1\n");
                                black_board[from_rank][from_file - 1] = "WR";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank][from_file - 1], "*", 1) == 0){
                                printk("case 1\n");
                                black_board[from_rank][from_file - 1] = "WR";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // up
                        case 2:
                            if(from_rank == 0){
                                break;
                            }
                            if (strncmp(black_board[from_rank - 1][from_file], "B", 1) == 0){
                                printk("case 2\n");
                                black_board[from_rank - 1][from_file] = "WR";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank - 1][from_file], "*", 1) == 0){
                                printk("case 2\n");
                                black_board[from_rank - 1][from_file] = "WR";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // down
                        case 3:
                            if(from_rank == 7){
                                break;
                            }
                            if (strncmp(black_board[from_rank + 1][from_file], "B", 1) == 0){
                                printk("case 3\n");
                                black_board[from_rank + 1][from_file] = "WR";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank + 1][from_file - 1], "*", 1) == 0){
                                printk("case 3\n");
                                black_board[from_rank + 1][from_file - 1] = "WR";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // right    
                        case 4:
                            if (from_file == 7){
                                break;
                            }
                            if (strncmp(black_board[from_rank][from_file + 1], "B", 1) == 0){
                                printk("case 4\n");
                                black_board[from_rank][from_file + 1] = "WR";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank][from_file + 1], "*", 1) == 0){
                                printk("case 4\n");
                                black_board[from_rank][from_file + 1] = "WR";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                    }
                }
                // bishop
                else if (strcmp(white_board[from_rank][from_file], "WB") == 0){
                    printk("BISHOP!\n");
                    option = (rand_num % 4 + 1);
                    // 8 cases
                    switch (option) {
                        // diagonal up left
                        case 1:
                        if (from_file == 0){
                                break;
                            }
                            if(from_rank == 0){
                                break;
                            }
                            if (strncmp(black_board[from_rank - 1][from_file - 1], "B", 1) == 0){
                                printk("case 1\n");
                                black_board[from_rank - 1][from_file - 1] = "WB";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank - 1][from_file - 1], "*", 1) == 0){
                                printk("case 1\n");
                                black_board[from_rank - 1][from_file - 1] = "WB";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // diagonal down left
                        case 2:
                            if (from_file == 0){
                                break;
                            }
                            if(from_rank == 7){
                                break;
                            }
                            if (strncmp(black_board[from_rank + 1][from_file - 1], "B", 1) == 0){
                                printk("case 2\n");
                                black_board[from_rank + 1][from_file - 1] = "WB";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank + 1][from_file - 1], "*", 1) == 0){
                                printk("case 2\n");
                                white_board[from_rank + 1][from_file - 1] = "WB";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // diagonal up right
                        case 3:
                            if (from_file == 7){
                                break;
                            }
                            if(from_rank == 0){
                                break;
                            }
                            if (strncmp(black_board[from_rank - 1][from_file + 1], "B", 1) == 0){
                                printk("case 3\n");
                                black_board[from_rank - 1][from_file + 1] = "WB";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank - 1][from_file + 1], "*", 1) == 0){
                                printk("case 3\n");
                                black_board[from_rank - 1][from_file + 1] = "WB";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // diagonal down right
                        case 4:
                            if (from_file == 7){
                                break;
                            }
                            if(from_rank == 7){
                                break;
                            }
                            if (strncmp(black_board[from_rank + 1][from_file + 1], "B", 1) == 0){
                                printk("case 4\n");
                                black_board[from_rank + 1][from_file + 1] = "WB";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank + 1][from_file + 1], "*", 1) == 0){
                                printk("case 4\n");
                                black_board[from_rank + 1][from_file + 1] = "WB";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                    }

                }
                // knight
                else if (strcmp(black_board[from_rank][from_file], "WN") == 0){
                    printk("KNIGHT!\n");
                    option = (rand_num % 8 + 1);
                    switch (option){
                        //two up one left
                        case 1:
                            if (from_file == 0){
                                break;
                            }
                            if(from_rank <= 1){
                                break;
                            }
                            if (strncmp(black_board[from_rank - 2][from_file - 1], "B", 1) == 0){
                                black_board[from_rank - 2][from_file - 1] = "WN";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            if (strncmp(black_board[from_rank - 2][from_file - 1], "*", 1) == 0){
                                black_board[from_rank - 2][from_file - 1] = "WN";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // two up one right    
                        case 2:
                            if (from_file == 7){
                                break;
                            }
                            if(from_rank <= 1){
                                break;
                            }
                            if (strncmp(black_board[from_rank - 2][from_file + 1], "B", 1) == 0){
                                black_board[from_rank - 2][from_file + 1] = "WN";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            if (strncmp(black_board[from_rank - 2][from_file + 1], "*", 1) == 0){
                                black_board[from_rank - 2][from_file + 1] = "WN";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // two left one up    
                        case 3:
                            if (from_file <= 1){
                                break;
                            }
                            if(from_rank == 0){
                                break;
                            }
                            if (strncmp(black_board[from_rank - 1][from_file - 2], "B", 1) == 0){
                                black_board[from_rank - 1][from_file - 2] = "WN";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            if (strncmp(black_board[from_rank - 1][from_file - 2], "*", 1) == 0){
                                black_board[from_rank - 1][from_file - 2] = "WN";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // two left one down    
                        case 4:
                            if (from_file <= 1){
                                break;
                            }
                            if(from_rank == 7){
                                break;
                            }
                            if (strncmp(black_board[from_rank + 1][from_file - 2], "B", 1) == 0){
                                black_board[from_rank + 1][from_file - 2] = "WN";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            if (strncmp(black_board[from_rank + 1][from_file - 2], "*", 1) == 0){
                                black_board[from_rank + 1][from_file - 2] = "WN";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // two down one left    
                        case 5:
                            if (from_file == 0){
                                break;
                            }
                            if(from_rank >= 6){
                                break;
                            }
                            if (strncmp(black_board[from_rank + 2][from_file - 1], "B", 1) == 0){
                                black_board[from_rank + 2][from_file - 1] = "WN";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            if (strncmp(black_board[from_rank + 2][from_file - 1], "*", 1) == 0){
                                black_board[from_rank + 2][from_file - 1] = "WN";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // two down one right    
                        case 6:
                            if (from_file == 7){
                                break;
                            }
                            if(from_rank >= 6){
                                break;
                            }
                            if (strncmp(black_board[from_rank + 2][from_file + 1], "B", 1) == 0){
                                black_board[from_rank + 2][from_file + 1] = "WN";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            if (strncmp(black_board[from_rank + 2][from_file + 1], "*", 1) == 0){
                                black_board[from_rank + 2][from_file + 1] = "WN";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // two right one down    
                        case 7:
                            if (from_file >= 6){
                                break;
                            }
                            if(from_rank == 7){
                                break;
                            }
                            if (strncmp(black_board[from_rank + 1][from_file + 2], "B", 1) == 0){
                                black_board[from_rank + 1][from_file + 2] = "WN";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            if (strncmp(black_board[from_rank + 1][from_file + 2], "*", 1) == 0){
                                black_board[from_rank + 1][from_file + 2] = "WN";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // two right one up
                        case 8:
                            if (from_file >= 6){
                                break;
                            }
                            if(from_rank == 0){
                                break;
                            }
                            if (strncmp(black_board[from_rank - 1][from_file + 2], "B", 1) == 0){
                                black_board[from_rank - 1][from_file + 2] = "WN";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            if (strncmp(black_board[from_rank - 1][from_file + 2], "*", 1) == 0){
                                black_board[from_rank - 1][from_file + 2] = "WN";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                    }
                    

                }
                // pawn
                else if (strcmp(black_board[from_rank][from_file], "WP") == 0){
                    option = (rand_num % 3 + 1);

                    switch (option){  
                        // diagonal down left
                        case 1:
                            if (from_file == 0){
                                break;
                            }
                            if (strncmp(black_board[from_rank + 1][from_file - 1], "B", 1) == 0){
                                black_board[from_rank + 1][from_file - 1] = "WP";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                                // promotion
                                if (from_rank == 6){
                                    black_board[from_rank + 1][from_file - 1] = "WN";
                                }
                            }
                            break;
                    
                        // forward
                        case 2:
                            if (strncmp(black_board[from_rank + 1][from_file], "*", 1) == 0){
                                black_board[from_rank + 1][from_file] = "WP";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                                // promotion
                                if (from_rank == 6){
                                    black_board[from_rank + 1][from_file - 1] = "WN";
                                }
                            }
                            break;

                        // diagonal down right
                        case 3:
                            if (from_file == 7){
                                break;
                            }
                            if (strncmp(black_board[from_rank + 1][from_file + 1], "B", 1) == 0){
                                black_board[from_rank + 1][from_file + 1] = "WP";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                                // promotion
                                if (from_rank == 6){
                                    black_board[from_rank + 1][from_file - 1] = "WN";
                                }
                            } 
                            break;
                    }

                }
                found_pawn = 0;
            }
            
        }
        


    } // white baord
    else if (chosen_color == 1){
         while (!found_move){
            printk("FOUND PAWN %d\n", found_pawn);
            rand_num = get_random_u32();
            from_rank = (rand_num % range);
            rand_num = get_random_u32();
            from_file = (rand_num % range);
            printk(" %d  %d\n", from_rank, from_file);
            if ((from_rank >= 0 || from_rank <= 7 ) && (from_file >= 0 || from_file <= 7 )){
                if (strncmp(white_board[from_rank][from_file], "B", 1) == 0){
                    found_pawn = 1;
                    printk("FOUND PAWN: %s\n", white_board[from_rank][from_file]);
                } 
            }
            rand_num = get_random_u32();

            if (found_pawn){
                rand_num = get_random_u32();
                // king
                if (strcmp(white_board[from_rank][from_file], "BK") == 0){
                    printk("KING!\n");
                    option = (rand_num % 8 + 1);
                    // 8 cases
                    switch (option) {
                        // diagonal up left
                        case 1:
                            if (from_file == 0){
                                break;
                            }
                            if(from_rank == 0){
                                break;
                            }
                            if (strncmp(white_board[from_rank - 1][from_file - 1], "W", 1) == 0){
                                printk("case 1\n");
                                white_board[from_rank - 1][from_file - 1] = "BK";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank - 1][from_file - 1], "*", 1) == 0){
                                printk("case 1\n");
                                white_board[from_rank - 1][from_file - 1] = "BK";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // left
                        case 2:
                            if (from_file == 0){
                                break;
                            }
                            if (strncmp(white_board[from_rank][from_file - 1], "W", 1) == 0){
                                printk("case 2\n");
                                white_board[from_rank][from_file - 1] = "BK";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank][from_file - 1], "*", 1) == 0){
                                printk("case 2\n");
                                white_board[from_rank][from_file - 1] = "BK";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // diagonal down left
                        case 3:
                            if (from_file == 0){
                                break;
                            }
                            if(from_rank == 7){
                                break;
                            }
                            if (strncmp(white_board[from_rank + 1][from_file - 1], "W", 1) == 0){
                                printk("case 3\n");
                                white_board[from_rank + 1][from_file - 1] = "BK";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank + 1][from_file - 1], "*", 1) == 0){
                                printk("case 3\n");
                                white_board[from_rank + 1][from_file - 1] = "BK";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // up
                        case 4:
                            if(from_rank == 0){
                                break;
                            }
                            if (strncmp(white_board[from_rank - 1][from_file], "W", 1) == 0){
                                printk("case 4\n");
                                white_board[from_rank - 1][from_file] = "BK";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank - 1][from_file], "*", 1) == 0){
                                printk("case 4\n");
                                white_board[from_rank - 1][from_file] = "BK";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // down right
                        case 5:
                            if (from_file == 7){
                                break;
                            }
                            if(from_rank == 7){
                                break;
                            }
                            if (strncmp(white_board[from_rank + 1][from_file + 1], "W", 1) == 0){
                                printk("case 5\n");
                                white_board[from_rank + 1][from_file + 1] = "BK";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank + 1][from_file + 1], "*", 1) == 0){
                                printk("case 5\n");
                                white_board[from_rank + 1][from_file + 1] = "BK";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // diagonal left up
                        case 6:
                            if (from_file == 7){
                                break;
                            }
                            if(from_rank == 0){
                                break;
                            }
                            if (strncmp(white_board[from_rank - 1][from_file + 1], "W", 1) == 0){
                                printk("case 6\n");
                                white_board[from_rank - 1][from_file + 1] = "BK";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank - 1][from_file + 1], "*", 1) == 0){
                                printk("case 6\n");
                                white_board[from_rank - 1][from_file + 1] = "BK";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // right    
                        case 7:
                            if (from_file == 7){
                                break;
                            }
                            if (strncmp(white_board[from_rank][from_file + 1], "W", 1) == 0){
                                printk("case 7\n");
                                white_board[from_rank][from_file + 1] = "BK";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank][from_file + 1], "*", 1) == 0){
                                printk("case 7\n");
                                white_board[from_rank][from_file + 1] = "BK";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // down
                        case 8:
                            if(from_rank == 7){
                                break;
                            }
                            if (strncmp(white_board[from_rank + 1][from_file], "W", 1) == 0){
                                printk("case 8\n");
                                white_board[from_rank + 1][from_file] = "BK";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank + 1][from_file], "*", 1) == 0){
                                printk("case 8\n");
                                white_board[from_rank + 1][from_file] = "BK";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                    }

                }
                // queen
                else if (strcmp(white_board[from_rank][from_file], "BQ") == 0){
                    printk("QUEEN!\n");
                    option = (rand_num % 8 + 1);
                    // 8 cases
                    switch (option) {
                        // diagonal up left
                        case 1:
                            if (from_file == 0){
                                break;
                            }
                            if(from_rank == 0){
                                break;
                            }
                            if (strncmp(white_board[from_rank - 1][from_file - 1], "W", 1) == 0){
                                printk("case 1\n");
                                white_board[from_rank - 1][from_file - 1] = "BQ";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank - 1][from_file - 1], "*", 1) == 0){
                                printk("case 1\n");
                                white_board[from_rank - 1][from_file - 1] = "BQ";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // left
                        case 2:
                            if (from_file == 0){
                                break;
                            }
                            if (strncmp(white_board[from_rank][from_file - 1], "W", 1) == 0){
                                printk("case 2\n");
                                white_board[from_rank][from_file - 1] = "BQ";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank][from_file - 1], "*", 1) == 0){
                                printk("case 2\n");
                                white_board[from_rank][from_file - 1] = "BQ";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // diagonal down left
                        case 3:
                            if (from_file == 0){
                                break;
                            }
                            if(from_rank == 7){
                                break;
                            }
                            if (strncmp(white_board[from_rank + 1][from_file - 1], "W", 1) == 0){
                                printk("case 3\n");
                                white_board[from_rank + 1][from_file - 1] = "BQ";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank + 1][from_file - 1], "*", 1) == 0){
                                printk("case 3\n");
                                white_board[from_rank + 1][from_file - 1] = "BQ";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // up
                        case 4:
                            if(from_rank == 0){
                                break;
                            }
                            if (strncmp(white_board[from_rank - 1][from_file], "W", 1) == 0){
                                printk("case 4\n");
                                white_board[from_rank - 1][from_file] = "BQ";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank - 1][from_file], "*", 1) == 0){
                                printk("case 4\n");
                                white_board[from_rank - 1][from_file] = "BQ";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // down right
                        case 5:
                            if (from_file == 7){
                                break;
                            }
                            if(from_rank == 7){
                                break;
                            }
                            if (strncmp(white_board[from_rank + 1][from_file + 1], "W", 1) == 0){
                                printk("case 5\n");
                                white_board[from_rank + 1][from_file + 1] = "BQ";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank + 1][from_file + 1], "*", 1) == 0){
                                printk("case 5\n");
                                white_board[from_rank + 1][from_file + 1] = "BQ";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // diagonal left up
                        case 6:
                            if (from_file == 7){
                                break;
                            }
                            if(from_rank == 0){
                                break;
                            }
                            if (strncmp(white_board[from_rank - 1][from_file + 1], "W", 1) == 0){
                                printk("case 6\n");
                                white_board[from_rank - 1][from_file + 1] = "BQ";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank - 1][from_file + 1], "*", 1) == 0){
                                printk("case 6\n");
                                white_board[from_rank - 1][from_file + 1] = "BQ";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // right    
                        case 7:
                            if (from_file == 7){
                                break;
                            }
                            if (strncmp(white_board[from_rank][from_file + 1], "W", 1) == 0){
                                printk("case 7\n");
                                white_board[from_rank][from_file + 1] = "BQ";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank][from_file + 1], "*", 1) == 0){
                                printk("case 7\n");
                                white_board[from_rank][from_file + 1] = "BQ";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // down
                        case 8:
                            if(from_rank == 7){
                                break;
                            }
                            if (strncmp(white_board[from_rank + 1][from_file], "W", 1) == 0){
                                printk("case 8\n");
                                white_board[from_rank + 1][from_file] = "BQ";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank + 1][from_file], "*", 1) == 0){
                                printk("case 8\n");
                                white_board[from_rank + 1][from_file] = "BQ";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                    }

                }
                // rook
                else if (strcmp(white_board[from_rank][from_file], "BR") == 0){
                    printk("ROOK!\n");

                    option = (rand_num % 4 + 1);
                    // 8 cases
                    switch (option) {
                        // left
                        case 1:
                            if (from_file == 0){
                                break;
                            }
                            if (strncmp(white_board[from_rank][from_file - 1], "W", 1) == 0){
                                printk("case 1\n");
                                white_board[from_rank][from_file - 1] = "BR";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank][from_file - 1], "*", 1) == 0){
                                printk("case 1\n");
                                white_board[from_rank][from_file - 1] = "BR";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // up
                        case 2:
                            if(from_rank == 0){
                                break;
                            }
                            if (strncmp(white_board[from_rank - 1][from_file], "W", 1) == 0){
                                printk("case 2\n");
                                white_board[from_rank - 1][from_file] = "BR";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank - 1][from_file], "*", 1) == 0){
                                printk("case 2\n");
                                white_board[from_rank - 1][from_file] = "BR";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // down
                        case 3:
                            if(from_rank == 7){
                                break;
                            }
                            if (strncmp(white_board[from_rank + 1][from_file], "W", 1) == 0){
                                printk("case 3\n");
                                white_board[from_rank + 1][from_file] = "BR";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank + 1][from_file - 1], "*", 1) == 0){
                                printk("case 3\n");
                                white_board[from_rank + 1][from_file - 1] = "BR";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // right    
                        case 4:
                            if (from_file == 7){
                                break;
                            }
                            if (strncmp(white_board[from_rank][from_file + 1], "W", 1) == 0){
                                printk("case 4\n");
                                white_board[from_rank][from_file + 1] = "BR";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank][from_file + 1], "*", 1) == 0){
                                printk("case 4\n");
                                white_board[from_rank][from_file + 1] = "BR";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                    }
                }
                // bishop
                else if (strcmp(white_board[from_rank][from_file], "BB") == 0){
                    printk("BISHOP!\n");
                    option = (rand_num % 4 + 1);
                    // 8 cases
                    switch (option) {
                        // diagonal up left
                        case 1:
                        if (from_file == 0){
                                break;
                            }
                            if(from_rank == 0){
                                break;
                            }
                            if (strncmp(white_board[from_rank - 1][from_file - 1], "W", 1) == 0){
                                printk("case 1\n");
                                white_board[from_rank - 1][from_file - 1] = "BB";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank - 1][from_file - 1], "*", 1) == 0){
                                printk("case 1\n");
                                white_board[from_rank - 1][from_file - 1] = "BB";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // diagonal down left
                        case 2:
                            if (from_file == 0){
                                break;
                            }
                            if(from_rank == 7){
                                break;
                            }
                            if (strncmp(white_board[from_rank + 1][from_file - 1], "W", 1) == 0){
                                printk("case 2\n");
                                white_board[from_rank + 1][from_file - 1] = "BB";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank + 1][from_file - 1], "*", 1) == 0){
                                printk("case 2\n");
                                white_board[from_rank + 1][from_file - 1] = "BB";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // diagonal up right
                        case 3:
                            if (from_file == 7){
                                break;
                            }
                            if(from_rank == 0){
                                break;
                            }
                            if (strncmp(white_board[from_rank - 1][from_file + 1], "W", 1) == 0){
                                printk("case 3\n");
                                white_board[from_rank - 1][from_file + 1] = "BB";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank - 1][from_file + 1], "*", 1) == 0){
                                printk("case 3\n");
                                white_board[from_rank - 1][from_file + 1] = "BB";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // diagonal down right
                        case 4:
                            if (from_file == 7){
                                break;
                            }
                            if(from_rank == 7){
                                break;
                            }
                            if (strncmp(white_board[from_rank + 1][from_file + 1], "W", 1) == 0){
                                printk("case 4\n");
                                white_board[from_rank + 1][from_file + 1] = "BB";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank + 1][from_file + 1], "*", 1) == 0){
                                printk("case 4\n");
                                white_board[from_rank + 1][from_file + 1] = "BB";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                    }

                }
                // knight
                else if (strcmp(white_board[from_rank][from_file], "BN") == 0){
                    printk("KNIGHT!\n");
                    option = (rand_num % 8 + 1);
                    switch (option){
                        //two up one left
                        case 1:
                            if (from_file == 0){
                                break;
                            }
                            if(from_rank <= 1){
                                break;
                            }
                            printk("case 1\n");
                            if (strncmp(white_board[from_rank - 2][from_file - 1], "W", 1) == 0){
                                printk("case 1\n");
                                white_board[from_rank - 2][from_file - 1] = "BN";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            if (strncmp(white_board[from_rank - 2][from_file - 1], "*", 1) == 0){
                                printk("case 1\n");
                                white_board[from_rank - 2][from_file - 1] = "BN";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // two up one right    
                        case 2:
                            if (from_file == 7){
                                break;
                            }
                            if(from_rank <= 1){
                                break;
                            }
                            printk("case 2\n");
                            if (strncmp(white_board[from_rank - 2][from_file + 1], "W", 1) == 0){
                                printk("case 2\n");
                                white_board[from_rank - 2][from_file + 1] = "BN";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            if (strncmp(white_board[from_rank - 2][from_file + 1], "*", 1) == 0){
                                printk("case 2\n");
                                white_board[from_rank - 2][from_file + 1] = "BN";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // two left one up    
                        case 3:
                            if (from_file <= 1){
                                break;
                            }
                            if(from_rank == 0){
                                break;
                            }
                            printk("case 3\n");
                            if (strncmp(white_board[from_rank - 1][from_file - 2], "W", 1) == 0){
                                printk("case 3\n");
                                white_board[from_rank - 1][from_file - 2] = "BN";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            if (strncmp(white_board[from_rank - 1][from_file - 2], "*", 1) == 0){
                                printk("case 3\n");
                                white_board[from_rank - 1][from_file - 2] = "BN";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // two left one down    
                        case 4:
                            if (from_file <= 1){
                                break;
                            }
                            if(from_rank == 7){
                                break;
                            }
                            printk("case 4\n");
                            if (strncmp(white_board[from_rank + 1][from_file - 2], "W", 1) == 0){
                                printk("case 4\n");
                                white_board[from_rank + 1][from_file - 2] = "BN";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            if (strncmp(white_board[from_rank + 1][from_file - 2], "*", 1) == 0){
                                printk("case 4\n");
                                white_board[from_rank + 1][from_file - 2] = "BN";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // two down one left    
                        case 5:
                            if (from_file == 0){
                                break;
                            }
                            if(from_rank >= 6){
                                break;
                            }
                            printk("case 5\n");
                            if (strncmp(white_board[from_rank + 2][from_file - 1], "W", 1) == 0){
                                printk("case 5\n");
                                white_board[from_rank + 2][from_file - 1] = "BN";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            if (strncmp(white_board[from_rank + 2][from_file - 1], "*", 1) == 0){
                                printk("case 5\n");
                                white_board[from_rank + 2][from_file - 1] = "BN";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // two down one right    
                        case 6:
                            if (from_file == 7){
                                break;
                            }
                            if(from_rank >= 6){
                                break;
                            }
                            printk("case 6\n");
                            if (strncmp(white_board[from_rank + 2][from_file + 1], "W", 1) == 0){
                                printk("case 6\n");
                                white_board[from_rank + 2][from_file + 1] = "BN";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            if (strncmp(white_board[from_rank + 2][from_file + 1], "*", 1) == 0){
                                printk("case 6\n");
                                white_board[from_rank + 2][from_file + 1] = "BN";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // two right one down    
                        case 7:
                            if (from_file >= 6){
                                break;
                            }
                            if(from_rank == 7){
                                break;
                            }
                            printk("case 7\n");
                            if (strncmp(white_board[from_rank + 1][from_file + 2], "W", 1) == 0){
                                printk("case 7\n");
                                white_board[from_rank + 1][from_file + 2] = "BN";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            if (strncmp(white_board[from_rank + 1][from_file + 2], "*", 1) == 0){
                                printk("case 7\n");
                                white_board[from_rank + 1][from_file + 2] = "BN";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                        // two right one up
                        case 8:
                            if (from_file >= 6){
                                break;
                            }
                            if(from_rank == 0){
                                break;
                            }
                            printk("case 8\n");
                            if (strncmp(white_board[from_rank - 1][from_file + 2], "W", 1) == 0){
                                printk("case 8\n");
                                white_board[from_rank - 1][from_file + 2] = "BN";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            if (strncmp(white_board[from_rank - 1][from_file + 2], "*", 1) == 0){
                                printk("case 8\n");
                                white_board[from_rank - 1][from_file + 2] = "BN";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            break;
                    }
                    

                }
                // pawn
                else if (strcmp(white_board[from_rank][from_file], "BP") == 0){
                    option = (rand_num % 3 + 1);

                    switch (option){  
                        // diagonal down left
                        case 1:
                            if (from_file == 0){
                                break;
                            }
                            if (strncmp(white_board[from_rank + 1][from_file - 1], "W", 1) == 0){
                                white_board[from_rank + 1][from_file - 1] = "BP";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                                // promotion
                                if (from_rank == 6){
                                    white_board[from_rank + 1][from_file - 1] = "BN";
                                }
                            }
                            break;
                    
                        // forward
                        case 2:
                            if (strncmp(white_board[from_rank + 1][from_file], "*", 1) == 0){
                                white_board[from_rank + 1][from_file] = "BP";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                                // promotion
                                if (from_rank == 6){
                                    white_board[from_rank + 1][from_file - 1] = "BN";
                                }
                            }
                            break;

                        // diagonal down right
                        case 3:
                            if (from_file == 7){
                                break;
                            }
                            if (strncmp(white_board[from_rank + 1][from_file + 1], "W", 1) == 0){
                                white_board[from_rank + 1][from_file + 1] = "BP";
                                white_board[from_rank][from_file] = "**";
                                found_move = 1;
                                // promotion
                                if (from_rank == 6){
                                    white_board[from_rank + 1][from_file - 1] = "BN";
                                }
                            } 
                            break;
                    }

                }
                found_pawn = 0;
            }
            
        }
        
    }
    strncpy(resp_buff, "OK\n", sizeof(resp_buff) - 1);
}

static void display_board(void){
    int file = 0;
    int rank = 0;
    char buff[256];
    int bytes = 0;
    // Print rank and file labels
    printk("DISPLAY BOARD\n");

    for (rank = 0; rank < 8; rank++) {
        for (file = 0; file < 8; file++) {
            // white board
            if (chosen_color == 1){
                bytes += snprintf(buff + bytes, sizeof(buff) - bytes, " %s", white_board[rank][file]); 
                if (bytes >= sizeof(buff) - 1) {
                    break;
                }
            }
            // black board
            else if (chosen_color == 0){
                bytes += snprintf(buff + bytes, sizeof(buff) - bytes, " %s", black_board[rank][file]); 
                if (bytes >= sizeof(buff) - 1) {
                    break;
                }
            }
            
        }
    bytes += snprintf(buff + bytes, sizeof(buff) - bytes, "\n");
    strncpy(resp_buff, buff, sizeof(resp_buff) - 1);

    }

}

static void setup_game(void){
    int rank = 0;
    int file = 0;
    for(rank = 0; rank < 8; rank++){
        for(file = 0; file < 8; file++){
            // white board
            if (chosen_color == 1){
                white_board[rank][file] = reset_white_board[rank][file];
            }
            // black board
            else if (chosen_color == 0){
                black_board[rank][file] = reset_black_board[rank][file];
            }
            
        }
    }
    return;
}

static int handle_comm(const char *comm){
    int status = 0;
    char comm_code[3];
    

    printk(KERN_INFO "HANDLE COMM\n");

    if (strlen(comm) < 3){
        strncpy(resp_buff, "INVFMT\n", sizeof(resp_buff) - 1);
        return -EINVAL;
    }

    // extract comm code and possible argument
    strncpy(comm_code, comm, 2); // copies number (00 - 04)
    comm_code[2] = '\0';

    //checks for argument
    if(comm[2] == ' '){
        arg = (char *)comm + 3;
    }

    printk(KERN_INFO "CURRENT COMM: %s\n", comm_code);
    printk(KERN_INFO "CURRENT ARG: %s\n", arg);

    if(strcmp(comm_code, "00") == 0){
        printk(KERN_INFO "Case 00 and player chose %s\n", arg);
        if(ongoing_game != 1){
            if (strcmp(arg, "W\n") == 0){
                chosen_color = 1;
            }
            else if (strcmp(arg, "B\n") == 0){
                chosen_color = 0;
            }
            else {
                strncpy(resp_buff, "INVFMT\n", sizeof(resp_buff) - 1);
                return -EINVAL;
            }
            setup_game();
            ongoing_game = 1;
            strncpy(resp_buff, "OK\n", sizeof(resp_buff) - 1);
        }
        else{
            strncpy(resp_buff, "UNKCMD\n", sizeof(resp_buff) - 1);
            return -EINVAL;
        }
    } 
    else if (strcmp(comm_code, "01") == 0) {
        printk(KERN_INFO "Case 01\n");
        if(ongoing_game != 1){
            strncpy(resp_buff, "NOGAME\n", sizeof(resp_buff) - 1);
        } else{
            display_board();
        }
    }
    else if (strcmp(comm_code, "02") == 0) {
        printk(KERN_INFO "Case 02\n");
        // theres no onoing game 
        if (ongoing_game == 0){
            strncpy(resp_buff, "NOGAME\n", sizeof(resp_buff) - 1);
        }
        // out of turn
        else if (whose_move == 1){
            strncpy(resp_buff, "OOT\n", sizeof(resp_buff) - 1);
        } else {
            printk(KERN_INFO "User's Turn\n");
            user_move(arg);
            whose_move = 1;
            /*
            if(chosen_color == 1){
                if(black_check(white_board)){
                    check = 1;
                    strncpy(resp_buff, "CHECK\n", sizeof(resp_buff) - 1);
                }
            } else {
                if(white_check(black_board)){
                    check = 1;
                    strncpy(resp_buff, "CHECK\n", sizeof(resp_buff) - 1);
                }
            }
            */
            
        }
    }
    else if (strcmp(comm_code, "03") == 0) {
        printk(KERN_INFO "Case 03\n");
        // there's no ongoing game
        if (ongoing_game == 0){
            strncpy(resp_buff, "NOGAME\n", sizeof(resp_buff) - 1);
        } 
        // out of turn
        else if (whose_move == 0){
            strncpy(resp_buff, "OOT\n", sizeof(resp_buff) - 1);
        } else {
            printk(KERN_INFO "CPU's Turn\n");
            cpu_move();
            whose_move = 0;
            /*
            if(chosen_color == 1){
                if(white_check(white_board)){
                    check = 1;
                    strncpy(resp_buff, "CHECK\n", sizeof(resp_buff) - 1);
                }
            } else {
                if(black_check(black_board)){
                    check = 1;
                    strncpy(resp_buff, "CHECK\n", sizeof(resp_buff) - 1);
                }
            }
            */
        }
    }
    else if (strcmp(comm_code, "04") == 0) {
        printk(KERN_INFO "Case 04\n");
        printk("The user resigned the game, the CPU is the winner\n");
        ongoing_game = 0;
        strncpy(resp_buff, "OK\n", sizeof(resp_buff) - 1);
    }
    else {
        strncpy(resp_buff, "INVFMT\n", sizeof(resp_buff) - 1);
        return -EINVAL;
    }

    return status;
}


static int chess_open(struct inode *inode, struct file *file) {
    return 0;
}

static int chess_release(struct inode *inode, struct file *file) {
    return 0;
}

static ssize_t chess_write(struct file *filp, const char __user *buffer, size_t count, loff_t *f_pos) {
    // Implement logic to handle user input (e.g., chess moves)
    char comm[32];
    int status;

    printk(KERN_INFO "Chess game received %zu bytes of data\n", count);

    if (count > (sizeof(comm) - 1)){
        printk(KERN_ERR "Chess game: Command too long\n");
        return -EINVAL;
    }

    if (copy_from_user(comm, buffer, count)){
        printk(KERN_ERR "Chess game: Failed to copy data from user\n");
        return -EFAULT;
    }

    comm[count] = '\0';

    status = handle_comm(comm);

    if (status < 0) {
        printk(KERN_ERR "Chess game: Error handling command\n");
        return status;
    }

    return count; // Acknowledge data reception (modify as needed)
}



static ssize_t chess_read(struct file *filp, char __user *buffer, size_t count, loff_t *f_pos) {
    size_t num_bytes;

    printk(KERN_INFO "Chess game read request for %zu bytes\n", count);

    if(*f_pos >= strlen(resp_buff)){
        return 0;
    }

    num_bytes = (strlen(resp_buff) - *f_pos);
    if(count < num_bytes){
        num_bytes = count;
    }

    if(copy_to_user(buffer, resp_buff + *f_pos, num_bytes)){
        return -EFAULT;
    }

    *f_pos += num_bytes;
    memset(resp_buff, 0, 4096);
    return num_bytes; 
}



static struct file_operations chess_fops = {
    .owner = THIS_MODULE,
    .open = chess_open,
    .write = chess_write,
    .read = chess_read,
    .release = chess_release,
};


static struct miscdevice chess_dev = {
    .minor = MISC_DYNAMIC_MINOR,
    .name = "chess",
    .fops = &chess_fops,
    .mode = 0666,
};

static int __init chess_init(void){
    int reg_status = 0;
    ongoing_game = 0;

    printk(KERN_INFO "Chess Init\n");

    reg_status = misc_register(&chess_dev);

    //checks if registration was successful 
    if(reg_status){
        printk(KERN_ERR "Failed to register chess dev");
        return reg_status;
    }
    return 0;
}

static void __exit chess_exit(void){
    printk(KERN_INFO "Chess Exit\n");
    misc_deregister(&chess_dev);
}

module_init(chess_init);
module_exit(chess_exit);