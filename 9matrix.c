#include <u.h>
#include <libc.h>
#include <draw.h>
#include <event.h>

Image *bg, *bright, *mid, *dim, *head;
int *drops, *speeds, *lengths, *counters;
char *grid;
int cols, rows;
int charw, charh;
char *chars = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz<>:;!@#$%^&*";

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
        drops[i] = nrand(rows);
        speeds[i] = 1 + nrand(3); /* 1 = fast, 3 = slow */
        lengths[i] = 5 + nrand(15); /* random trail length */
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
        /* different speed per column, like real cmatrix */
        counters[i]++;
        if(counters[i] < speeds[i])
            continue;
        counters[i] = 0;

        int x = screen->r.min.x + i * charw;
        int heady = drops[i];
        int tail = heady - lengths[i];

        /* erase old tail */
        if(tail >= 0 && tail < rows){
            Point tp = Pt(x, screen->r.min.y + tail * charh);
            draw(screen, Rect(tp.x, tp.y, tp.x + charw, tp.y + charh), bg, nil, ZP);
        }

        /* fade the old head to bright green, keep same char, don't change it */
        if(heady-1 >= 0 && heady-1 < rows){
            Point pp = Pt(x, screen->r.min.y + (heady-1) * charh);
            buf[0] = grid[i*rows + (heady-1)];
            /* erase then redraw same char in green */
            draw(screen, Rect(pp.x, pp.y, pp.x + charw, pp.y + charh), bg, nil, ZP);
            string(screen, pp, bright, ZP, font, buf);
        }

        /* dim the middle of the trail */
        int midpos = heady - lengths[i]/2;
        if(midpos >= 0 && midpos < rows){
            Point mp = Pt(x, screen->r.min.y + midpos * charh);
            buf[0] = grid[i*rows + midpos];
            draw(screen, Rect(mp.x, mp.y, mp.x + charw, mp.y + charh), bg, nil, ZP);
            string(screen, mp, dim, ZP, font, buf);
        }

        /* randomly mutate one char in the trail sometimes, like cmatrix does */
        if(nrand(100) < 5){
            int mut = nrand(rows);
            grid[i*rows + mut] = chars[nrand(len)];
        }

        /* draw new bright head */
        if(heady >= 0 && heady < rows){
            grid[i*rows + heady] = chars[nrand(len)];
            Point hp = Pt(x, screen->r.min.y + heady * charh);
            buf[0] = grid[i*rows + heady];
            string(screen, hp, head, ZP, font, buf);
        }

        drops[i]++;
        if(drops[i] >= rows + lengths[i]){
            drops[i] = 0;
            lengths[i] = 5 + nrand(15);
            speeds[i] = 1 + nrand(3);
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
    bright = allocimage(display, Rect(0,0,1,1), screen->chan, 1, 0x00FF00FF);
    mid = allocimage(display, Rect(0,0,1,1), screen->chan, 1, 0x00AA00FF);
    dim = allocimage(display, Rect(0,0,1,1), screen->chan, 1, 0x004400FF);
    head = allocimage(display, Rect(0,0,1,1), screen->chan, 1, 0xFFFFFFFF);
    if(bg == nil || bright == nil || dim == nil || head == nil)
        sysfatal("allocimage failed");

    eresized(0);
    einit(Emouse|Ekeyboard);
    etimer(0, 45);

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
