#include <u.h>
#include <libc.h>
#include <draw.h>
#include <event.h>

Image *bg, *green, *head;
int *drops, *speeds, *lengths, *counters;
char *grid;
int cols, rows;
int charw, charh;
char *chars = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789<>*+-=:;!@#$%^&";

void
eresized(int new)
{
    if(new && getwindow(display, Refnone) < 0)
        sysfatal("can't reattach to window");
    if(screen == nil || font == nil)
        return;

    charw = stringwidth(font, "M");
    charh = font->height;
    if(charw <= 0) charw = 10;
    if(charh <= 0) charh = 13;

    cols = Dx(screen->r) / charw;
    rows = Dy(screen->r) / charh;
    if(cols <= 0) cols = 1;
    if(rows <= 0) rows = 1;

    free(drops); free(speeds); free(lengths); free(counters); free(grid);
    drops = malloc(cols * sizeof(int));
    speeds = malloc(cols * sizeof(int));
    lengths = malloc(cols * sizeof(int));
    counters = malloc(cols * sizeof(int));
    grid = malloc(cols * rows);
    if(drops == nil || speeds == nil || lengths == nil || counters == nil || grid == nil)
        sysfatal("malloc failed");

    for(int i = 0; i < cols; i++){
        /* start off-screen so they fall in like real rain, not pop in middle */
        lengths[i] = 15 + nrand(20); /* LONG trails now, 15-35 */
        drops[i] = -nrand(rows); /* start above screen */
        speeds[i] = 2 + nrand(3); /* 2,3,4 = SLOW, bigger = slower */
        counters[i] = 0;
    }
    for(int i = 0; i < cols * rows; i++)
        grid[i] = chars[nrand(strlen(chars))];

    if(bg != nil)
        draw(screen, screen->r, bg, nil, ZP);
}

void
drawframe(void)
{
    if(rows <= 0 || cols <= 0 || drops == nil || grid == nil)
        return;

    char buf[2];
    buf[1] = 0;
    int len = strlen(chars);

    for(int i = 0; i < cols; i++){
        counters[i]++;
        if(counters[i] < speeds[i])
            continue;
        counters[i] = 0;

        int x = screen->r.min.x + i * charw;
        int heady = drops[i];
        int tail = heady - lengths[i];

        /* 1. erase tail, ONLY this, no redraw */
        if(tail >= 0 && tail < rows){
            Point tp = Pt(x, screen->r.min.y + tail * charh);
            draw(screen, Rect(tp.x, tp.y, tp.x + charw, tp.y + charh), bg, nil, ZP);
        }

        /* 2. fade old head to green, ONLY once, not every frame */
        int oldhead = heady - 1;
        if(oldhead >= 0 && oldhead < rows){
            Point op = Pt(x, screen->r.min.y + oldhead * charh);
            buf[0] = grid[i*rows + oldhead];
            /* erase white, draw green - only for this one cell */
            draw(screen, Rect(op.x, op.y, op.x + charw, op.y + charh), bg, nil, ZP);
            string(screen, op, green, ZP, font, buf);
        }

        /* 3. draw new head white */
        if(heady >= 0 && heady < rows){
            grid[i*rows + heady] = chars[nrand(len)];
            Point hp = Pt(x, screen->r.min.y + heady * charh);
            buf[0] = grid[i*rows + heady];
            string(screen, hp, head, ZP, font, buf);
        }

        drops[i]++;
        if(drops[i] >= rows + lengths[i]){
            drops[i] = -nrand(10);
            lengths[i] = 15 + nrand(20);
            speeds[i] = 2 + nrand(3);
        }
    }
    flushimage(display, 1);
}

void
main(int argc, char *argv[])
{
    USED(argc); USED(argv);
    srand(time(nil));
    if(initdraw(nil, nil, "9matrix") < 0)
        sysfatal("initdraw failed");

    bg = allocimage(display, Rect(0,0,1,1), screen->chan, 1, 0x000000FF);
    green = allocimage(display, Rect(0,0,1,1), screen->chan, 1, 0x00FF00FF);
    head = allocimage(display, Rect(0,0,1,1), screen->chan, 1, 0xFFFFFFFF);
    if(bg == nil || green == nil || head == nil)
        sysfatal("allocimage failed");

    eresized(0);
    einit(Emouse|Ekeyboard);
    etimer(0, 90); /* SLOWER - 90ms not 45ms */

    Event e;
    for(;;){
        int n = event(&e);
        if(getwindow(display, Refnone) >= 0)
            eresized(0);
        if(n & Ekeyboard){
            if(e.kbdc == 'q' || e.kbdc == 0x1b)
                exits(nil);
        }
        if(n & Emouse){
            if(e.mouse.buttons & 4)
                exits(nil);
        }
        drawframe();
    }
}
