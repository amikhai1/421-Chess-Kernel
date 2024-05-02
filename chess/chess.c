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
//static char move_comm[4096];
static int chosen_color; // black: 0, white: 1
static int ongoing_game = 0; // no game: 0, game in progress: 1
static int whose_move = 0; // user:0, cpu:1 CHANGE BACK TO ZERO LATER
static int check = 0;
static int mate = 0;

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

static int user_move(char * move_comm){
    printk("USER'S MOVE\n");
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
    if (move_comm[2] < 'a' || move_comm[2] > 'z' || move_comm[5] < 'a' || move_comm[5] > 'z'){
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
    if ((strlen(move_comm) == 10) && ((move_comm[7] != 'x') || (move_comm[7] != 'y'))){
        strncpy(resp_buff, "INVFMT\n", sizeof(resp_buff) - 1);
        printk("wrong format either x or y\n");
        return -EINVAL;

    } else if ((strlen(move_comm) == 13) && ((move_comm[7] != 'x') && (move_comm[10] != 'y'))){
        strncpy(resp_buff, "INVFMT\n", sizeof(resp_buff) - 1);
        printk("wrong format either x or y or wrong order\n");
        return -EINVAL;
    }

    // ACTUAL GAMEPLAY
    // white board user is white
    if(chosen_color == 1){  
        if (move_comm[0] != 'W'){
            strncpy(resp_buff, "UNKCMD\n", sizeof(resp_buff) - 1);
            printk("You cannot use opponent's pieces\n");
            return -EINVAL;
        }
        
        

    // black board user is black    
    }else if(chosen_color == 0){
        if (move_comm[0] != 'B'){
            strncpy(resp_buff, "UNKCMD\n", sizeof(resp_buff) - 1);
            printk("You cannot use opponent's pieces\n");
            return -EINVAL;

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
            printk("FOUND PAWN %d\n", found_pawn);
            rand_num = get_random_u32();
            from_rank = (rand_num % range);
            rand_num = get_random_u32();
            from_file = (rand_num % range);
            printk(" %d  %d\n", from_rank, from_file);
            if ((from_rank >= 0 || from_rank <= 7 ) && (from_file >= 0 || from_file <= 7 )){
                if (strncmp(black_board[from_rank][from_file], "W", 1) == 0){
                    found_pawn = 1;
                    printk("FOUND PAWN: %s\n", black_board[from_rank][from_file]);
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
                                printk("case 1\n");
                                black_board[from_rank - 1][from_file - 1] = "WK";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank - 1][from_file - 1], "*", 1) == 0){
                                printk("case 1\n");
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
                                printk("case 2\n");
                                black_board[from_rank][from_file - 1] = "WK";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank][from_file - 1], "*", 1) == 0){
                                printk("case 2\n");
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
                                printk("case 3\n");
                                black_board[from_rank + 1][from_file - 1] = "WK";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank + 1][from_file - 1], "*", 1) == 0){
                                printk("case 3\n");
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
                                printk("case 4\n");
                                black_board[from_rank - 1][from_file] = "WK";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank - 1][from_file], "*", 1) == 0){
                                printk("case 4\n");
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
                                printk("case 5\n");
                                black_board[from_rank + 1][from_file + 1] = "WK";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank + 1][from_file + 1], "*", 1) == 0){
                                printk("case 5\n");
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
                                printk("case 6\n");
                                black_board[from_rank - 1][from_file + 1] = "WK";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank - 1][from_file + 1], "*", 1) == 0){
                                printk("case 6\n");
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
                                printk("case 7\n");
                                black_board[from_rank][from_file + 1] = "WK";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank][from_file + 1], "*", 1) == 0){
                                printk("case 7\n");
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
                                printk("case 8\n");
                                black_board[from_rank + 1][from_file] = "WK";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank + 1][from_file], "*", 1) == 0){
                                printk("case 8\n");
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
                                printk("case 1\n");
                                black_board[from_rank - 1][from_file - 1] = "WQ";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(white_board[from_rank - 1][from_file - 1], "*", 1) == 0){
                                printk("case 1\n");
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
                                printk("case 2\n");
                                black_board[from_rank][from_file - 1] = "WQ";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank][from_file - 1], "*", 1) == 0){
                                printk("case 2\n");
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
                                printk("case 3\n");
                                black_board[from_rank + 1][from_file - 1] = "WQ";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank + 1][from_file - 1], "*", 1) == 0){
                                printk("case 3\n");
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
                                printk("case 4\n");
                                black_board[from_rank - 1][from_file] = "WQ";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank - 1][from_file], "*", 1) == 0){
                                printk("case 4\n");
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
                                printk("case 5\n");
                                black_board[from_rank + 1][from_file + 1] = "WQ";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank + 1][from_file + 1], "*", 1) == 0){
                                printk("case 5\n");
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
                                printk("case 6\n");
                                black_board[from_rank - 1][from_file + 1] = "WQ";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank - 1][from_file + 1], "*", 1) == 0){
                                printk("case 6\n");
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
                                printk("case 7\n");
                                black_board[from_rank][from_file + 1] = "WQ";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank][from_file + 1], "*", 1) == 0){
                                printk("case 7\n");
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
                                printk("case 8\n");
                                black_board[from_rank + 1][from_file] = "WQ";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            } 
                            if (strncmp(black_board[from_rank + 1][from_file], "*", 1) == 0){
                                printk("case 8\n");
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
                            printk("case 1\n");
                            if (strncmp(black_board[from_rank - 2][from_file - 1], "B", 1) == 0){
                                printk("case 1\n");
                                black_board[from_rank - 2][from_file - 1] = "WN";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            if (strncmp(black_board[from_rank - 2][from_file - 1], "*", 1) == 0){
                                printk("case 1\n");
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
                            printk("case 2\n");
                            if (strncmp(black_board[from_rank - 2][from_file + 1], "B", 1) == 0){
                                printk("case 2\n");
                                black_board[from_rank - 2][from_file + 1] = "WN";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            if (strncmp(black_board[from_rank - 2][from_file + 1], "*", 1) == 0){
                                printk("case 2\n");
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
                            printk("case 3\n");
                            if (strncmp(black_board[from_rank - 1][from_file - 2], "B", 1) == 0){
                                printk("case 3\n");
                                black_board[from_rank - 1][from_file - 2] = "WN";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            if (strncmp(black_board[from_rank - 1][from_file - 2], "*", 1) == 0){
                                printk("case 3\n");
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
                            printk("case 4\n");
                            if (strncmp(black_board[from_rank + 1][from_file - 2], "B", 1) == 0){
                                printk("case 4\n");
                                black_board[from_rank + 1][from_file - 2] = "WN";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            if (strncmp(black_board[from_rank + 1][from_file - 2], "*", 1) == 0){
                                printk("case 4\n");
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
                            printk("case 5\n");
                            if (strncmp(black_board[from_rank + 2][from_file - 1], "B", 1) == 0){
                                printk("case 5\n");
                                black_board[from_rank + 2][from_file - 1] = "WN";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            if (strncmp(black_board[from_rank + 2][from_file - 1], "*", 1) == 0){
                                printk("case 5\n");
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
                            printk("case 6\n");
                            if (strncmp(black_board[from_rank + 2][from_file + 1], "B", 1) == 0){
                                printk("case 6\n");
                                black_board[from_rank + 2][from_file + 1] = "WN";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            if (strncmp(black_board[from_rank + 2][from_file + 1], "*", 1) == 0){
                                printk("case 6\n");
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
                            printk("case 7\n");
                            if (strncmp(black_board[from_rank + 1][from_file + 2], "B", 1) == 0){
                                printk("case 7\n");
                                black_board[from_rank + 1][from_file + 2] = "WN";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            if (strncmp(black_board[from_rank + 1][from_file + 2], "*", 1) == 0){
                                printk("case 7\n");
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
                            printk("case 8\n");
                            if (strncmp(black_board[from_rank - 1][from_file + 2], "B", 1) == 0){
                                printk("case 8\n");
                                black_board[from_rank - 1][from_file + 2] = "WN";
                                black_board[from_rank][from_file] = "**";
                                found_move = 1;
                            }
                            if (strncmp(black_board[from_rank - 1][from_file + 2], "*", 1) == 0){
                                printk("case 8\n");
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
                    printk("PAWN: %d\n", option);

                    switch (option){  
                        // diagonal down left
                        case 1:
                            if (from_file == 0){
                                break;
                            }
                            printk("case 1\n");
                            if (strncmp(black_board[from_rank + 1][from_file - 1], "B", 1) == 0){
                                printk("case 1\n");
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
                            printk("case 2\n");
                            if (strncmp(black_board[from_rank + 1][from_file], "*", 1) == 0){
                                printk("case 2\n");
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
                            printk("case 3\n");
                            if (strncmp(black_board[from_rank + 1][from_file + 1], "B", 1) == 0){
                                printk("case 3\n");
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
                printk("FLAGS: %d %d\n", found_move, found_pawn);
                found_pawn = 0;
            }
            
        }
        printk("NOW CHECK MOVES");
        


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
                    printk("PAWN: %d\n", option);

                    switch (option){  
                        // diagonal down left
                        case 1:
                            if (from_file == 0){
                                break;
                            }
                            printk("case 1\n");
                            if (strncmp(white_board[from_rank + 1][from_file - 1], "W", 1) == 0){
                                printk("case 1\n");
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
                            printk("case 2\n");
                            if (strncmp(white_board[from_rank + 1][from_file], "*", 1) == 0){
                                printk("case 2\n");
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
                            printk("case 3\n");
                            if (strncmp(white_board[from_rank + 1][from_file + 1], "W", 1) == 0){
                                printk("case 3\n");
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
                printk("FLAGS: %d %d\n", found_move, found_pawn);
                found_pawn = 0;
            }
            
        }
        printk("NOW CHECK MOVES");
        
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

    if (strlen(comm) > 13 || strlen(comm) < 3){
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
            //strncpy(move_comm, arg, sizeof(move_comm) - 1);
            user_move(arg);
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

    //memset(comm_code, 0, sizeof(comm_code));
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