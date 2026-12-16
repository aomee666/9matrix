#include <u.h>
#include <libc.h>
#include <draw.h>
#include <event.h>

Image *fg, *bg, *head;
int *drops;
int cols, rows;
char *chars = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";

void
eresized(int new)
{
    if(new && getwindow(display, Refnone) < 0)
        sysfatal("can't reattach to window");

    if(font == nil)
        return;
    if(font->width <= 0 || font->height <= 0)
        return;

    cols = Dx(screen->r) / font->width;
    rows = Dy(screen->r) / font->height;

    if(cols <= 0)
        cols = 1;
    if(rows <= 0)
        rows = 1;

    free(drops);
    drops = malloc(cols * sizeof(int));
    if(drops == nil)
        sysfatal("malloc failed");

    for(int i = 0; i < cols; i++)
        drops[i] = nrand(rows);

    draw(screen, screen->r, bg, nil, ZP);
}

void
main(int argc, char *argv[])
{
    USED(argc);
    USED(argv);

    srand(time(nil));

    if(initdraw(nil, nil, "9matrix") < 0)
        sysfatal("initdraw failed");

    bg = allocimage(display, Rect(0,0,1,1), screen->chan, 1, DBlack);
    fg = allocimage(display, Rect(0,0,1,1), screen->chan, 1, DGreen);
    head = allocimage(display, Rect(0,0,1,1), screen->chan, 1, DWhite);

    if(bg == nil || fg == nil || head == nil)
        sysfatal("allocimage failed");

    eresized(0);
    einit(Emouse|Ekeyboard);

    char buf[2];
    buf[1] = 0;
    int len = strlen(chars);

    for(;;){
        if(rows <= 0 || cols <= 0 || drops == nil){
            sleep(50);
            continue;
        }

        /* draw one step */
        for(int i = 0; i < cols; i++){
            int x = screen->r.min.x + i * font->width;
            int y = screen->r.min.y + drops[i] * font->height;
            Point p = Pt(x, y);

            /* dim the previous char */
            int prev = drops[i] - 1;
            if(prev >= 0 && prev < rows){
                Point prevp = Pt(x, screen->r.min.y + prev * font->height);
                buf[0] = chars[nrand(len)];
                draw(screen, Rect(prevp.x, prevp.y, prevp.x + font->width, prevp.y + font->height), bg, nil, ZP);
                string(screen, prevp, fg, ZP, font, buf);
            }

            /* erase tail */
            int tail = drops[i] - 12;
            if(tail >= 0 && tail < rows){
                Point tailp = Pt(x, screen->r.min.y + tail * font->height);
                draw(screen, Rect(tailp.x, tailp.y, tailp.x + font->width, tailp.y + font->height), bg, nil, ZP);
            }

            /* draw bright head */
            buf[0] = chars[nrand(len)];
            string(screen, p, head, ZP, font, buf);

            /* move down, wrap safely - rows is never 0 here */
            drops[i] = (drops[i] + 1) % rows;
            if(nrand(100) > 98)
                drops[i] = 0;
        }

        flushimage(display, 1);

        /* exit on q or ESC */
        if(nbrecv(event->c, nil) > 0){
            if(event->kbdc == 'q' || event->kbdc == 0x1b)
                exits(nil);
            if(event->kind == Emouse && event->mouse.buttons & 4)
                exits(nil);
        }
        sleep(65);
    }
}