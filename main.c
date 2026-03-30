#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <termios.h>

// todo : add 16 bit, 32 bit viewer too like hex dump


struct termios orig;

void disableRawMode() {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig);
}

void enableRawMode() {
    tcgetattr(STDIN_FILENO, &orig); // saves original terminal settings 

    struct termios raw = orig; // copy to we dont destroy original terminal settings
    raw.c_lflag &= ~(ICANON | ECHO ); // icanon is no waiting for enter, ixon is for ctrl + stuff
    raw.c_iflag &= ~(IXON);

    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw); //to put terminal in raw mode, there are three tcs modes we use flush here
    atexit(disableRawMode); // restore when program exits
}

int output(char **name) {

    unsigned int cursor = 0; 

    char display_buffer[1000];

    unsigned char buffer[16]; //cuz bytes are from 0 to 256, 16 bytes is common block size
    size_t bytes_read;
    unsigned int offset = 0;
    unsigned int temp;

    FILE *fptr_read = fopen(name[1], "rb"); //rawbytes

    if (fptr_read == NULL) {
        printf("Error in Opening File.\n");
        return 1;
    }

    //fread gives raw bytes => this is rendering loop
    while ((bytes_read = fread(buffer,  1, 16, fptr_read)) > 0) {

        temp = snprintf(display_buffer+cursor, sizeof(display_buffer), "%08x ", offset); //0 is for padding, this is reading hex
        cursor+=temp;
        
        //hex section
        for (int i = 0; i < 16; i++) {
            if (i < bytes_read) {
                temp = snprintf(display_buffer+cursor, sizeof(display_buffer), "%02x ", buffer[i]);
                cursor+=temp;
            }
            else {
                temp = snprintf(display_buffer+cursor, sizeof(display_buffer), "  "); //padding
                cursor+=temp;
            }
        }

        temp = snprintf(display_buffer, sizeof(display_buffer), " ");
        cursor+=temp;

        //ascii section
        for (int i = 0; i < bytes_read; i++) {
            if (buffer[i] >= 32 && buffer[i] <= 126) {
                temp = snprintf(display_buffer+cursor, sizeof(display_buffer), "%c", buffer[i]); 
                cursor+=temp;
            }
            else {
                temp = snprintf(display_buffer+cursor, sizeof(display_buffer), ".");
                cursor+=temp;
            }
        }

        temp = snprintf(display_buffer+cursor, sizeof(display_buffer), "\n"); //finish rendering one row
        cursor+=temp;
        offset += bytes_read;

    }

    fclose(fptr_read);

    enableRawMode();

    for (int i = 0; i < cursor; i++) {
        write(STDOUT_FILENO, &display_buffer[i], 1);
    }

    disableRawMode();

    return 0;
}


int main(int argc, char **argv) {

    if (argc != 2) {
        printf("Usage: ./m <file>\n");
        return 1;
    }

    output(argv);

   
    return 0;

}
