#include <u.h>
#include <libc.h>
#include <draw.h>
#include <event.h>

Image *bg, *fg, *head;
int cols, rows;
int *drops;

char *chars = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz@#$%&*";

void
eresized(int new)
{
	if(new && getwindow(display, Refnone) < 0)
		sysfatal("can't reattach to window");
	
	cols = Dx(screen->r) / font->width;
	rows = Dy(screen->r) / font->height;
	drops = realloc(drops, cols * sizeof(int));
	for(int i = 0; i < cols; i++)
		drops[i] = nrand(rows);
	
	draw(screen, screen->r, bg, nil, ZP);
}

void
main(void)
{
	Event e;
	char buf[2];
	int len = strlen(chars);

	srand(time(0));
	if(initdraw(nil, nil, "matrix") < 0)
		sysfatal("initdraw failed: %r");

	bg = allocimage(display, Rect(0,0,1,1), screen->chan, 1, DBlack);
	fg = allocimage(display, Rect(0,0,1,1), screen->chan, 1, 0x00AA00FF);
	head = allocimage(display, Rect(0,0,1,1), screen->chan, 1, 0xAAFFAAFF);

	einit(Emouse|Ekeyboard);
	eresized(0);

	buf[1] = '\0';
	for(;;){
		while(ecanread(Emouse|Ekeyboard)){
			if(event(&e) == Ekeyboard && (e.kbdc == 'q' || e.kbdc == 0x7F))
				exits(nil);
		}

		for(int i = 0; i < cols; i++){
			Point p = addpt(screen->r.min, Pt(i * font->width, drops[i] * font->height));
			Rectangle r = Rect(p.x, p.y, p.x + font->width, p.y + font->height);
			
			/* Draw bright leading character */
			buf[0] = chars[nrand(len)];
			draw(screen, r, bg, nil, ZP);
			string(screen, p, head, ZP, font, buf);

			/* Dim the previous character in the trail */
			if(drops[i] > 0){
				Point prev = subpt(p, Pt(0, font->height));
				Rectangle pr = Rect(prev.x, prev.y, prev.x + font->width, prev.y + font->height);
				buf[0] = chars[nrand(len)];
				draw(screen, pr, bg, nil, ZP);
				string(screen, prev, fg, ZP, font, buf);
			}

			/* Erase tail */
			int tail_y = drops[i] - 12;
			if(tail_y < 0) tail_y += rows;
			Point tp = addpt(screen->r.min, Pt(i * font->width, tail_y * font->height));
			draw(screen, Rect(tp.x, tp.y, tp.x + font->width, tp.y + font->height), bg, nil, ZP);

			drops[i] = (drops[i] + 1) % rows;
		}
		flushimage(display, 1);
		sleep(65);
	}
}