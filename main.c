//main.c 

#include "gba.h"

void sync()
{
    while(REG_DISPLAY_VCOUNT >= 160);
    while(REG_DISPLAY-VCOUNT < 160);

}

void drawRect(struct Rect r, uint16 color) 
{
    for(int i = 0; i < r.h; i++)
    {
        for(int j = 0; j < r.w; j++)
        {
            SCREEN_BUFFER[SCREEN_WIDTH * (i+ r.y) + (j +r.x)] = color;


        }


    }



}
void init7seg()
{
    //initialize my rectangles into the correct spots
    a.w = 16;
    a.h = 4;
    f.w = 4;
    f.h = 16;
    d = g =a;
    b = c = e = f;



a.x = d.x = e.x = f.x = g.x = SCREEN_WIDTH/2;
b.x = c.x = a.x + a.w;

a.y = b.y = f.y = 0;
c.y = e.y = g.y = b.y +b.h - a.h;
d.y = g.y + b.h -a.h;

}

void draw7seg(uint16 color, uint8 value)
{
        //ex: value = 0111, 0111 | 0001 = 0001
        uint8 z = value & 1;
        uint8 y = value & 2;
        uint8 x = value & 4;
        uint8 w = value & 8; 

        //z = (value & 1) ? 1 : 0;


        //Boolean expression we got from the kmap for segment A
        if (w || y || (x && z) || (!x && !z))
                drawRect(a, color);

        // Segment B
        if (!x || (!y && !z) || (y && z))
        drawRect(b, color);

        // Segment C
        if (x || !y || z)
        drawRect(c, color);

        // Segment D
        if (w || (!y && !z) || (x && !y) || (x && z))
        drawRect(d, color);

        // Segment E
        if (w || (x && !z) || (!y && !z))
        drawRect(e, color);

        // Segment F
        if (w || (!x && !z) || (x && !y) || (x && z))
        drawRect(f, color);

        // Segment G
        if (w || (x && !y) || (!x && y) || (x && z))
        drawRect(g, color);

        /*
        drawRect(a, color);
        drawRect(b, color);    
        drawRect(c, color);
        drawRect(d, color);
        drawRect(e, color);
        drawRect(f, color);
        drawRect(g, color);
        */

}//Coloring all 7 Rects


int main() 
{
    REG_DISPLAY = VIDEO_MODE | BG_MODE;

    init7seg();
uint8 counter = 0;


    a.w = 16;
    a.h = 8;
    a.x = SCREEN_WIDTH/2;
    a.y = 0;




    while (1)
    {
            sync();
            //This is erasing the previous frame
            draw7Seg(0x0000, 8);

            if (!(REG_DISPLAY_INPUT & A) && !down)
            {
                //counter = (counter > 9) ? 0:counter + 1;
                counter++;
                if(counter > 9)
                    counter = 0;
                down = 1;
                

            }
            


    }//end of while loop




    return 0;
}//end of main