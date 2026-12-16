#include <u.h>
#include <libc.h>
#include <draw.h>
#include <event.h>

Image *fg, *bg, *head;
int *drops;
int cols, rows;
int charw, charh;
char *chars = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";

void
eresized(int new)
{
    if(new && getwindow(display, Refnone) < 0)
        sysfatal("can't reattach to window");

    if(screen == nil)
        return;
    if(font == nil)
        return;

    /* FIX: font->width is 0 for proportional fonts, use stringwidth instead */
    charw = stringwidth(font, "M");
    charh = font->height;
    if(charw <= 0)
        charw = 10;
    if(charh <= 0)
        charh = 13;

    cols = Dx(screen->r) / charw;
    rows = Dy(screen->r) / charh;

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

    if(bg != nil)
        draw(screen, screen->r, bg, nil, ZP);
}

void
drawframe(void)
{
    if(rows <= 0 || cols <= 0 || drops == nil)
        return;

    char buf[2];
    buf[1] = 0;
    int len = strlen(chars);

    for(int i = 0; i < cols; i++){
        int x = screen->r.min.x + i * charw;
        int y = screen->r.min.y + drops[i] * charh;
        Point p = Pt(x, y);

        int prev = drops[i] - 1;
        if(prev >= 0 && prev < rows){
            Point prevp = Pt(x, screen->r.min.y + prev * charh);
            buf[0] = chars[nrand(len)];
            draw(screen, Rect(prevp.x, prevp.y, prevp.x + charw, prevp.y + charh), bg, nil, ZP);
            string(screen, prevp, fg, ZP, font, buf);
        }

        int tail = drops[i] - 12;
        if(tail >= 0 && tail < rows){
            Point tailp = Pt(x, screen->r.min.y + tail * charh);
            draw(screen, Rect(tailp.x, tailp.y, tailp.x + charw, tailp.y + charh), bg, nil, ZP);
        }

        buf[0] = chars[nrand(len)];
        string(screen, p, head, ZP, font, buf);

        drops[i] = (drops[i] + 1) % rows;
        if(nrand(100) > 98)
            drops[i] = 0;
    }
    flushimage(display, 1);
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
    etimer(0, 65);

    Event e;
    for(;;){
        int n = event(&e);

        if(getwindow(display, Refnone) >= 0){
            eresized(0);
        }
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
