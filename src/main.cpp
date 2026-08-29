#include "i_video.h"

int main(int argc, char**argv){
    (void)argc;   // SDL wants the (int, char**) signature on some platforms;
    (void)argv;   // silence -Wunused-parameter until we actually parse args.

    I_InitGraphics();
    while(I_PollEvents()){
        // Test pattern: horizontal bands walking through the palette.
        // The stride is SCREENWIDTH -- the length of one ROW, not the row count.
        for(int y=0; y<SCREENHEIGHT; y++){
            for(int x=0; x<SCREENWIDTH; x++){
                screen[y * SCREENWIDTH + x] = (byte)(y & 255);
            }
        }
        I_FinishUpdate();
    }
    I_ShutdownGraphics();
    return 0;
}
