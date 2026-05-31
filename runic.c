#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

//Structura lsystem retine continutul unui fisier cu extensia lsys.
typedef struct {
	char *axiom;
	int rule_num;
	char **rules;
	char *name;
} lsystem;

//Structura ppm retine continutul unui fisier cu extensia ppm.
typedef struct {
	char name[128];
	char header[3];
	int width;
	int height;
	int maxval;
	unsigned char *pixels;
} ppm;
//Structura turtle retine argumentele comenzii TURTLE.
typedef struct {
	int x;
	int y;
	int move_step;
	int angle;
	int angle_step;
	int turtle_n;
	int r;
	int g;
	int b;
} turtle;

//Structura glyph retine informatiile despre un glif dintr-un fisier cu
//extensia bdf.
typedef struct {
	int codepoint;
	int width, height;
	int xoff, yoff;
	int dwidth;
	unsigned char *bitmap;
} glyph;

//Structura font retine informatiile relevante pentru problema dintr-un fisier
//cu extensia bdf.
typedef struct {
	char name[50000];
	char filename[128];
	int glyph_count;
	glyph **glyphs;
} font;

//Functia free_lsystem elibereaza memoria folosita pentru o variabila de tip
//lsystem.
void free_lsystem(lsystem *ls)
{
	if (!ls)
		return;

	free(ls->name);
	free(ls->axiom);

	for (int i = 0; i < ls->rule_num; i++)
		free(ls->rules[i]);

	free(ls->rules);
	free(ls);
}

//Functia free_ppm elibereaza memoria folosita pentru o variabila de tip ppm.
void free_ppm(ppm *img)
{
	if (!img)
		return;

	if (img->pixels)
		free(img->pixels);

	free(img);
}

//Functia free_font elibereaza memoria folosita pentru o variabila de tip font.
void free_font(font *f)
{
	if (!f)
		return;

	for (int i = 0; i < f->glyph_count; i++) {
		free(f->glyphs[i]->bitmap);
		free(f->glyphs[i]);
	}

	free(f->glyphs);
	free(f);
}

//Enumerarea command_type retine numele tuturor tipurilor de comenzi undoable.
typedef enum {
	cmd_lsystem,
	cmd_load,
	cmd_turtle,
	cmd_font,
	cmd_type
} command_type;

//Structura action retine fiecare comanda undoable si informatii relevante
//pentru fiecare: pentru LSYSTEM retine fisierul care era incarcat inainte si
//dupa comanda, pentru LOAD retine imaginea care era incarcata inainte si dupa
//comanda, pentru TURTLE retine argumentele comenzii, pentru FONT retine fontul
//care era incarcat inainte si dupa comanda si pentru TYPE retine argumentele
//comenzii.
typedef struct {
	command_type type;
	lsystem *ls_before;
	lsystem *ls_after;

	ppm *img_before;
	ppm *img_after;

	turtle *turt;

	font *font_before;
	font *font_after;

	char *typed_text;
	int type_x, type_y;
	int type_r, type_g, type_b;
} action;

//Structura stack reprezinta o stiva pentru variabilele de tip action.
typedef struct {
	action * items[5000];
	int top;
} stack;

//Functia push adauga o variabila de tip action in varful stivei.
void push(stack *s, action *value)
{
	s->items[++s->top] = value;
}

//Functia pop returneaza si scoate variabila de tip action din varful stivei.
action *pop(stack *s)
{
	return s->items[s->top--];
}

//Functia is_empty returneaza 1 daca stiva este goala i si 0 daca nu este.
int is_empty(stack *s)
{
	if (s->top == -1)
		return 1;
	else
		return 0;
}

//Functia copy_lsystem creeaza un deep copy pentru o variabila de tip lsystem.
lsystem *copy_lsystem(lsystem *src)
{
	lsystem *dst = malloc(sizeof(lsystem));
	dst->rule_num = src->rule_num;

	dst->name = malloc(50);
	strcpy(dst->name, src->name);

	dst->axiom = malloc(50);
	strcpy(dst->axiom, src->axiom);

	dst->rules = malloc(src->rule_num * sizeof(char *));

	for (int i = 0; i < src->rule_num; i++) {
		dst->rules[i] = malloc(strlen(src->rules[i]) + 1);
		strcpy(dst->rules[i], src->rules[i]);
	}

	return dst;
}

//Functia copy_lsystem creeaza un deep copy pentru o variabila de tip ppm.
ppm *copy_ppm(ppm *src)
{
	if (!src)
		return NULL;

	ppm *dst = malloc(sizeof(ppm));
	if (!dst)
		return NULL;

	strcpy(dst->name, src->name);
	strcpy(dst->header, src->header);
	dst->width  = src->width;
	dst->height = src->height;
	dst->maxval = src->maxval;

	if (src->pixels) {
		int size = src->width * src->height * 3;
		dst->pixels = malloc(size);
		memcpy(dst->pixels, src->pixels, size);
	} else {
		dst->pixels = NULL;
	}

	return dst;
}

//Functia copy_lsystem creeaza un deep copy pentru o variabila de tip font.
font *copy_font(font *src)
{
	if (!src)
		return NULL;

	font *dst = malloc(sizeof(font));
	if (!dst)
		return NULL;

	strcpy(dst->name, src->name);
	strcpy(dst->filename, src->filename);
	dst->glyph_count = src->glyph_count;
	dst->glyphs = malloc(sizeof(glyph *) * dst->glyph_count);

	if (!dst->glyphs) {
		free(dst);
		return NULL;
	}

	for (int i = 0; i < dst->glyph_count; i++) {
		glyph *g = src->glyphs[i];
		glyph *ng = malloc(sizeof(glyph));

		if (!ng) {
			continue;
		}

		ng->codepoint = g->codepoint;
		ng->width = g->width;
		ng->height = g->height;
		ng->xoff = g->xoff;
		ng->yoff = g->yoff;
		ng->dwidth = g->dwidth;
		if (g->bitmap && g->width > 0 && g->height > 0) {
			int bytes = (int)g->width * (int)g->height;
			ng->bitmap = malloc(bytes);
			if (ng->bitmap)
				memcpy(ng->bitmap, g->bitmap, bytes);

		} else {
			ng->bitmap = NULL;
		}
		dst->glyphs[i] = ng;
	}

	return dst;
}

//Functia free_stack elibereaza memoria unei variabile de tip stack.
void free_stack(stack *s)
{
	for (int i = 0; i <= s->top; i++) {
		free_lsystem(s->items[i]->ls_before);
		free_lsystem(s->items[i]->ls_after);
		free_ppm(s->items[i]->img_before);
		free_ppm(s->items[i]->img_after);
		free(s->items[i]->turt);
		free(s->items[i]->typed_text);
		free_font(s->items[i]->font_before);
		free_font(s->items[i]->font_after);
		free(s->items[i]);
	}
	s->top = -1;
}

//Functia undo ia fiecare command_type de variabila action si actioneaza
//corespunzator pentru fiecare: pentru comenzile LOAD, TURTLE si TYPE, face ca
//imaginea curenta incarcata sa devina cea care era inaintea comenzii sau NULL
//daca nu era una incarcata, pentru LSYSTEM schimba lsystem-ul curent sa fie
//cel care era inaintea comenzii sau NULL daca nu exista, iar pentru FONT
//fontul curent devine cel dinaintea comenzii sau NULL daca nu exista.
//De asemenea, apeleaza functia pop pentru a elimina si a folosi variabila de
//tip action aflata in varful stivei undo_stack.
void undo(lsystem **cur_ls, ppm **cur_img, ppm **final_img,
		  font **cur_font, stack *undo_stack, stack *redo_stack)
{
	if (is_empty(undo_stack)) {
		printf("Nothing to undo\n");
		return;
	}

	action *a = pop(undo_stack);
	push(redo_stack, a);

	if (a->type == cmd_load || a->type == cmd_turtle || a->type == cmd_type) {
		if (*cur_img)
			free_ppm(*cur_img);
		*cur_img = a->img_before ? copy_ppm(a->img_before) : NULL;
		if (*final_img)
			free_ppm(*final_img);
		*final_img = *cur_img ? copy_ppm(*cur_img) : NULL;
	}

	if (a->type == cmd_lsystem) {
		if (*cur_ls)
			free_lsystem(*cur_ls);

		*cur_ls = a->ls_before ? copy_lsystem(a->ls_before) : NULL;
	}

	if (a->type == cmd_font) {
		if (*cur_font)
			free_font(*cur_font);

		*cur_font = a->font_before ? copy_font(a->font_before) : NULL;
	}
}

//Functia redo ia fiecare command_type de variabila action si actioneaza
//corespunzator pentru fiecare: pentru comenzile LOAD, TURTLE si TYPE modifica
//imaginea curenta si cea finala sa fie cea de dupa terminarea comenzii undone,
//pentru LSYSTEM face ca lsystem-ul curentsa devina cel de dupa terminarea
//comenzii undone, iar pentru FONT fontul curent devine cel de dupa terminarea
//comenzii undone. Pentru fiecare comanda afiseaza si mesajul specific de
//terminare al comenzii. De asemenea, apeleaza functia pop pentru a elimina si
//a folosi variabila de tip action aflata in varful stivei redo_stack.
void redo(lsystem **cur_ls, ppm **cur_img, ppm **final_img,
		  font **cur_font, stack *undo_stack, stack *redo_stack)
{
	if (is_empty(redo_stack)) {
		printf("Nothing to redo\n");
		return;
	}

	action *a = pop(redo_stack);
	push(undo_stack, a);
	if (a->type == cmd_load || a->type == cmd_turtle || a->type == cmd_type) {
		if (*cur_img)
			free_ppm(*cur_img);
		*cur_img = a->img_after ? copy_ppm(a->img_after) : NULL;
		if (*final_img)
			free_ppm(*final_img);
		*final_img = *cur_img ? copy_ppm(*cur_img) : NULL;
	}

	if (a->type == cmd_lsystem) {
		if (*cur_ls)
			free_lsystem(*cur_ls);

		*cur_ls = a->ls_after ? copy_lsystem(a->ls_after) : NULL;
		printf("Loaded %s (L-system with %d rules)\n", (*cur_ls)->name,
			   (*cur_ls)->rule_num);
	}

	if (a->type == cmd_load && *cur_img) {
		printf("Loaded %s (PPM image %dx%d)\n", (*cur_img)->name,
			   (*cur_img)->width, (*cur_img)->height);
	}

	if (a->type == cmd_turtle) {
		printf("Drawing done\n");
	}

	if (a->type == cmd_font) {
		if (*cur_font)
			free_font(*cur_font);

		*cur_font = a->font_after ? copy_font(a->font_after) : NULL;
		printf("Loaded %s (bitmap font %s)\n", (*cur_font)->filename,
			   (*cur_font)->name);
	}

	if (a->type == cmd_type) {
		printf("Text written\n");
	}
}

//Functia lsystem_command retine informatiile despre fisierul cu extensia lsys
//incarcat inainte de comanda in a->ls_before, apoi deschide si citeste un
//fisier cu extensia lsys citit de la tastatura si retine din el axioma,
//numarul de reguli si regulile sistemului. La sfarsit copiaza lsystem-ul
//curent in a->ls_after si adauga noul lsystem in stiva undo_stack si afiseaza
//mesajul de incarcare al sistemului. In plus, la inceput, reseteaza stiva
//redo_stack.
void lsystem_command(lsystem **current, stack *undo_stack, stack *redo_stack)
{
	free_stack(redo_stack);

	action *a = malloc(sizeof(action));
	a->type = cmd_lsystem;
	a->img_before = NULL;
	a->img_after = NULL;
	a->turt = NULL;
	a->typed_text = NULL;
	a->font_before = NULL;
	a->font_after = NULL;

	if (*current) {
		a->ls_before = copy_lsystem(*current);
	} else {
		a->ls_before = NULL;
	}

	char filename[128];
	scanf(" %128s", filename);
	FILE *fp = fopen(filename, "r");

	if (!fp) {
		printf("Failed to load %s\n", filename);
		free_lsystem(a->ls_before);
		free(a);
	} else {
		if (!*current) {
			*current = malloc(sizeof(lsystem));
			(*current)->name = malloc(50);
			(*current)->axiom = malloc(50);
			(*current)->rules = malloc(51 * sizeof(char *));
			(*current)->rule_num = 0;
		}

		strcpy((*current)->name, filename);
		for (int i = 0; i < (*current)->rule_num; i++) {
			free((*current)->rules[i]);
		}

		fgets((*current)->axiom, 50, fp);
		(*current)->axiom[strcspn((*current)->axiom, "\n")] = '\0';
		fscanf(fp, "%d\n", &(*current)->rule_num);

		for (int i = 0; i < (*current)->rule_num; i++) {
			(*current)->rules[i] = (char *)malloc(51 * sizeof(char));
			fgets((*current)->rules[i], 51, fp);
			(*current)->rules[i][strcspn((*current)->rules[i], "\n")] = '\0';
		}

		fclose(fp);
		printf("Loaded %s (L-system with %d rules)\n", (*current)->name,
			   (*current)->rule_num);
		a->ls_after = copy_lsystem(*current);
		push(undo_stack, a);
	}
}

//Functia derive_command calculeaza initial lungimea sirului de caractere la
//finalul comenzii DERIVE pentru a putea aloca memorie sirului de cractere
//final. Apoi prelucreaza axioma din lsystem-ul incarcat de der_count ori,
//folosindu-se de regulile retinute din acel sistem. la sfarsit afiseaza
//axioma prelucrata. La inceput elibereaza si stiva redo_stack.
void derive_command(lsystem *current, stack *redo_stack)
{
	free_stack(redo_stack);
	int der_count;
	scanf("%d", &der_count);

	if (!current || current->name[0] == '\0') {
		printf("No L-system loaded\n");
	} else {
		char *copy = (char *)malloc((strlen(current->axiom) + 1) *
					 sizeof(char));
		strcpy(copy, current->axiom);

		while (der_count > 0) {
			int len = strlen(copy);
			int new_len = 0;
			for (int i = 0; i < len; i++) {
				int matched = 0;

				for (int j = 0; j < current->rule_num  && !matched; j++) {
					if (copy[i] == current->rules[j][0]) {
						new_len += strlen(current->rules[j] + 2);
						matched = 1;
					}
				}
				if (matched == 0)
					new_len += 1;

			}
			char *next = malloc(new_len + 1);

			if (!next) {
				free(copy);
				exit(EXIT_FAILURE);
			}

			int pos = 0;
			for (int i = 0; i < len; i++) {
				int matched = 0;
				for (int j = 0; j < current->rule_num && !matched; j++) {
					if (copy[i] == current->rules[j][0]) {
						char *rhs = current->rules[j] + 2;
						int rhs_len = strlen(rhs);
						memcpy(next + pos, rhs, rhs_len);
						pos += rhs_len;
						matched = 1;
					}
				}

				if (!matched) {
					next[pos++] = copy[i];
				}

			}
			next[pos] = '\0';
			free(copy);
			copy = next;
			der_count--;
		}

		printf("%s\n", copy);
		free(copy);
	}
}

//Functia load_command copiaza informatiile imaginii incarcate inaintea
//comenzii in a->img_before, apoi retine informatiile dintr-un fisier ppm si le
//retine in variabila de tip ppm. In plus, la inceput elibereaza stiva
//redo_stack si adauga, la sfarsit, comanda in stiva undo_stack, afiseaza
//mesajul de incarcare al imaginii si retine noua imagine in a->img_after.
void load_command(ppm **current, stack *undo_stack, stack *redo_stack)
{
	free_stack(redo_stack);

	action *a = malloc(sizeof(action));
	a->type = cmd_load;
	a->ls_before = NULL;
	a->ls_after = NULL;
	a->turt = NULL;
	a->typed_text = NULL;
	a->font_before = NULL;
	a->font_after = NULL;

	if (*current) {
		a->img_before = copy_ppm(*current);
	} else {
		a->img_before = NULL;
	}

	char filename[128];
	scanf("%127s", filename);
	FILE *fp = fopen(filename, "rb");
	if (!fp) {
		printf("Failed to load %s\n", filename);
		free_ppm(a->img_before);
		free(a);
		return;
	}

	ppm *img = malloc(sizeof(ppm));
	strcpy(img->name, filename);
	fscanf(fp, "%2s", img->header);
	fscanf(fp, "%d %d %d", &img->width, &img->height, &img->maxval);
	fgetc(fp);

	int size = img->width * img->height * 3;
	img->pixels = malloc(size);
	fread(img->pixels, 1, size, fp);
	fclose(fp);
	printf("Loaded %s (PPM image %dx%d)\n", img->name, img->width,
		   img->height);

	if (*current)
		free_ppm(*current);

	*current = img;
	a->img_after = copy_ppm(img);
	push(undo_stack, a);
}

//Structura turtle_state retine pozitia la care se afla testoasa, unghiul ei
//si culoarea.
typedef struct {
	double x;
	double y;
	int angle;
	int r, g, b;
} turtle_state;

//Structura turtle_stack reprezinta stiva comenzii TURTLE pentru ca testoasa
//sa se poata intoarce la o anumita pozitie.
typedef struct {
	turtle_state items[10000];
	int top;
} turtle_stack;

//Functia add_state adauga informatia despre o testoasa la un anumit moment
//dat in stiva comenzii.
void add_state(turtle_stack *s, turtle_state info)
{
	s->items[++s->top] = info;
}

//Functia get_state returneaza informatiile despre testoasa aflata in varful
//stivei.
turtle_state get_state(turtle_stack *s)
{
	return s->items[s->top];
}

//Functia remove_state sterge elimina variabila de tip turtle_state aflata in
//varful stivei
void remove_state(turtle_stack *s)
{
	s->top--;
}

//Functia draw_pixel verifica daca un pixel este aflat in imagine si, dace
//este, ii modifica culoarea.
void draw_pixel(ppm *img, int x, int y, unsigned char r, unsigned char g,
				unsigned char b)
{
	if (x < 0 || x >= img->width || y < 0 || y >= img->height) {
		return;
	}
	int index = ((int)y * img->width + (int)x) * 3;
	img->pixels[index + 0] = r;
	img->pixels[index + 1] = g;
	img->pixels[index + 2] = b;
}

//Functia draw_line reprezinta Algoritmul lui Bresenham pentru linii.
void draw_line(ppm *img, int x0, int y0, int x1, int y1, unsigned char r,
			   unsigned char g, unsigned char b)
{
	int dx = abs(x1 - x0);
	int sx = (x0 < x1) ? 1 : -1;
	int dy = -abs(y1 - y0);
	int sy = (y0 < y1) ? 1 : -1;
	int err = dx + dy;

	while (1) {
		draw_pixel(img, x0, y0, r, g, b);
		if (x0 == x1 && y0 == y1)
			break;

		int e2 = 2 * err;
		if (e2 >= dy) {
			err += dy;
			x0 += sx;
		}
		if (e2 <= dx) {
			err += dx;
			y0 += sy;
		}
	}
}

//Functia draw deriveaza axioma lsystemului curent si salveaza rezultatul
//intr-un sir de caractere, apoi pentru fiecare caracter din sir compara cu
//caracterele relevante pentru comanda (F, +, -, [, ]) si modifica imaginea
//curenta.
void draw(action *a, lsystem *current_ls, ppm *final_ppm)
{
	turtle_stack s = {.top = -1};
	char *copy = (char *)malloc((strlen(current_ls->axiom) + 1) *
				 sizeof(char));

	strcpy(copy, current_ls->axiom);
	int der_count = a->turt->turtle_n;

	while (der_count > 0) {
		int len = strlen(copy);
		int new_len = 0;

		for (int i = 0; i < len; i++) {
			int matched = 0;

			for (int j = 0; j < current_ls->rule_num  && !matched; j++) {
				if (copy[i] == current_ls->rules[j][0]) {
					new_len += strlen(current_ls->rules[j] + 2);
					matched = 1;
				}
			}

			if (matched == 0)
				new_len += 1;
		}

		char *next = malloc(new_len + 1);
		if (!next) {
			free(copy);
			exit(EXIT_FAILURE);
		}

		int pos = 0;
		for (int i = 0; i < len; i++) {
			int matched = 0;
			for (int j = 0; j < current_ls->rule_num && !matched; j++) {
				if (copy[i] == current_ls->rules[j][0]) {
					char *rhs = current_ls->rules[j] + 2;
					int rhs_len = strlen(rhs);
					memcpy(next + pos, rhs, rhs_len);
					pos += rhs_len;
					matched = 1;
				}
			}

			if (!matched)
				next[pos++] = copy[i];
		}
		next[pos] = '\0';
		free(copy);
		copy = next;
		der_count--;
	}

	turtle_state t;
	t.x = a->turt->x;
	t.y = (final_ppm->height - 1) - a->turt->y;
	t.r = a->turt->r;
	t.g = a->turt->g;
	t.b = a->turt->b;
	t.angle = a->turt->angle;

	double PI = acos(-1.0);
	for (int i = 0; copy[i] != '\0'; i++) {
		char c = copy[i];

		if (c == 'F') {
			double rad = t.angle * PI / 180.0;
			double new_x = t.x + a->turt->move_step * cos(rad);
			double new_y = t.y - a->turt->move_step * sin(rad);
			draw_line(final_ppm, (int)round(t.x), (int)round(t.y),
					  (int)round(new_x), (int)round(new_y), t.r, t.g, t.b);
			t.x = new_x;
			t.y = new_y;
		}

		if (c == '+')
			t.angle = (t.angle + a->turt->angle_step) % 360;

		if (c == '-')
			t.angle = (t.angle - a->turt->angle_step + 360) % 360;

		if (c == '[')
			add_state(&s, t);

		if (c == ']') {
			t = get_state(&s);
			remove_state(&s);
		}
	}
	free(copy);
}

//Functia turtle_command retine argumentele comenzii primite la tastatura si
//si le foloseste in apelul functia draw, desenand in imaginea curenta axioma
//derivata. Afiseaza mesajul de finalizare si adauga la undo_stack copia
//acestei comenzi si actualizeaza final_ppm cu nou aimagine. La inceput
//reseteaza stiva redo_stack.
void turtle_command(lsystem *current_ls, ppm **current_ppm, ppm **final_ppm,
					stack *undo_stack, stack *redo_stack)
{
	free_stack(redo_stack);

	action *a = malloc(sizeof(action));
	a->type = cmd_turtle;
	a->ls_before = NULL;
	a->ls_after = NULL;
	a->img_before = NULL;
	a->img_after = NULL;
	a->typed_text = NULL;
	a->font_before = NULL;
	a->font_after = NULL;
	a->turt = malloc(sizeof(turtle));

	int ok = 1;
	if (!current_ls || current_ls->name[0] == '\0') {
		printf("No L-system loaded\n");
		if (*final_ppm) {
			free_ppm(*final_ppm);
		}

		if (*current_ppm) {
			*final_ppm = copy_ppm(*current_ppm);
		} else {
			*final_ppm = NULL;
		}

		ok = 0;
	}

	ppm *base_img = NULL;

	if (*final_ppm) {
		base_img = *final_ppm;
	} else {
		base_img = *current_ppm;
	}

	if (!base_img) {
		printf("No image loaded\n");
		ok = 0;
	}

	if (!ok) {
		free(a->turt);
		free(a);
		return;
	}

	a->img_before = copy_ppm(base_img);
	scanf("%d%d%d%d%d%d%d%d%d", &a->turt->x, &a->turt->y, &a->turt->move_step,
		  &a->turt->angle, &a->turt->angle_step, &a->turt->turtle_n,
		  &a->turt->r, &a->turt->g, &a->turt->b);

	ppm *old_final = *final_ppm;
	*final_ppm = copy_ppm(base_img);

	if (old_final)
		free_ppm(old_final);

	draw(a, current_ls, *final_ppm);
	a->img_after = copy_ppm(*final_ppm);
	printf("Drawing done\n");

	push(undo_stack, a);
	if (*current_ppm)
		free_ppm(*current_ppm);

	*current_ppm = copy_ppm(*final_ppm);
}

//Functia save_command salveaza continutul variabilei final_pp, intr-un fiser
//nou cu numele primit la tastatura.
void save_command(ppm *final_ppm)
{
	if (!final_ppm) {
		printf("No image to save\n");
		return;
	}

	ppm *img = final_ppm;
	char filename[128];
	scanf("%128s", filename);

	FILE *fp = fopen(filename, "wb");
	if (!fp) {
		return;
	}

	fprintf(fp, "P6\n%d %d\n255\n", img->width, img->height);
	size_t size = img->width * img->height * 3;
	fwrite(img->pixels, 1, size, fp);
	fclose(fp);
	printf("Saved %s\n", filename);

	if (!final_ppm) {
		free_ppm(img);
	}
}

//functia skip_until_endchar citeste linii dintr-un fisier pana cand intalneste
//o linie ce incepe cu ENDCHAR.
void skip_until_endchar(FILE *fp, char *line)
{
	while (fgets(line, 1024, fp))
		if (!strncmp(line, "ENDCHAR", 7))
			return;
}

//Functia hex_to_bytes transforma un sir de caractere hex in bytes reali.
//Verifica daca lungimea este para si, daca este, ia cate 2 caractere hex si
//le converteste in cate un byte. Returneaza numarul de bytes obtinuti sau -1
//in caz de eroare.
int hex_to_bytes(char *hex, unsigned char *out)
{
	int len = strlen(hex);
	if (len % 2)
		return -1;

	int count = len / 2;

	for (int i = 0; i < count; i++) {
		if (sscanf(hex + 2 * i, "%2hhx", &out[i]) != 1)
			return -1;
	}

	return count;
}

//functia parse_bitmap citeste sectiunea BITMAP a unei glif dintr-un fisier cu
//extensia bdf si: verifica daca dimensiunile glifei sunt valide, aloca memorie
//pentru bitmap, iar pentru fiecare linie hex o citeste ca text (adaugand un 0
//in fata daca numarul de caractere este impar), converteste de la hex la bytes
//folosind functia hex_to_bytes si extrage ficare bit din byte si il pune in
//bitmap.
void parse_bitmap(FILE *fp, glyph *gl, char *line)
{
	if (gl->width <= 0 || gl->height <= 0) {
		skip_until_endchar(fp, line);
		return;
	}

	int total = gl->width * gl->height;
	gl->bitmap = malloc(total);

	if (!gl->bitmap) {
		skip_until_endchar(fp, line);
		return;
	}

	for (int r = 0; r < gl->height; r++) {
		if (!fgets(line, 1024, fp))
			break;

		line[strcspn(line, "\n")] = 0;
		char buf[2048];
		int L = strlen(line);

		if (L % 2) {
			buf[0] = '0';
			memcpy(buf + 1, line, L + 1);
			L++;
		} else
			memcpy(buf, line, L + 1);

		unsigned char row[1024];
		int nbytes = hex_to_bytes(buf, row);
		if (nbytes < 0)
			continue;

		for (int c = 0; c < gl->width; c++) {
			int b = c / 8, bit = 7 - (c % 8);
			int pix = (b < nbytes) ? ((row[b] >> bit) & 1) : 0;
			gl->bitmap[r * gl->width + c] = pix;
		}
	}
}

//Functia parse_glyph citeste o singura glifa si pentru ea creeaza o variabila
//de tip glyph. Cauta si citeste ENCODING pentru codul ascii al caracterului,
//DWIDTH pentru saptiul ocupat de caracter la afisare, BBX pentru bounding
//box-ul caracterului si BITMAP pentru bitmap-ul caracterului (folosind
//parse_bitmap). Se opreste cand intampina ENDCHAR.
glyph *parse_glyph(FILE *fp, char *line)
{
	glyph *gl = calloc(1, sizeof(glyph));
	while (fgets(line, 1024, fp)) {
		if (!strncmp(line, "ENCODING ", 9)) {
			gl->codepoint = atoi(line + 9);
			continue;
		}

		if (!strncmp(line, "DWIDTH ", 7)) {
			if (sscanf(line + 7, "%d", &gl->dwidth) != 1)
				return NULL;
			continue;
		}

		if (!strncmp(line, "BBX ", 4)) {
			if (sscanf(line + 4, "%d %d %d %d", &gl->width, &gl->height,
					   &gl->xoff, &gl->yoff) != 4)
				return NULL;

			continue;
		}

		if (!strncmp(line, "BITMAP", 6)) {
			parse_bitmap(fp, gl, line);
			continue;
		}

		if (!strncmp(line, "ENDCHAR", 7))
			break;
	}
	return gl;
}

//Functia load_bdf incarca un font dintr-un fisier cu extensia bdf. Deschide
//fisierul, citeste numele fontului de pe linia ce contine FONT, sare peste
//sectiunea STARTOFPROPERTIES, retine numarul de glife de pe linia cu CHARS,
//iar pentru fiecare glifa cauta STARTCHAR, apeleaza parse_glyph si adauga
//glifa in vectorul f->glyphs. La sfarsit, returneaza structura font.
font *load_bdf(char *filename)
{
	FILE *fp = fopen(filename, "r");
	if (!fp)
		return NULL;

	font *f = calloc(1, sizeof(font));
	char font_line[50000];

	while (fgets(font_line, 50000, fp))
		if (!strncmp(font_line, "FONT ", 5)) {
			font_line[strcspn(font_line, "\n")] = 0;
			strncpy(f->name, font_line + 5, sizeof(f->name) - 1);
			break;
		}

	char line[1024];
	while (fgets(line, 1024, fp)) {
		if (!strncmp(line, "STARTPROPERTIES", 15)) {
			while (fgets(line, 1024, fp) &&
				   strncmp(line, "ENDPROPERTIES", 13))
				;
			continue;
		}
		if (!strncmp(line, "CHARS ", 6))
			break;
	}

	int count = 0;
	if (sscanf(line + 6, "%d", &count) != 1) {
		fclose(fp);
		return NULL;
	}

	for (int i = 0; i < count; i++) {
		while (fgets(line, 1024, fp) && strncmp(line, "STARTCHAR", 9))
			;
		glyph *gl = parse_glyph(fp, line);
		f->glyphs = realloc(f->glyphs, sizeof(glyph *) * (f->glyph_count + 1));
		f->glyphs[f->glyph_count++] = gl;
	}

	fclose(fp);
	return f;
}

//Functia font_command incarca un fisier bdf si ii retine informatiile
//relevante, folosindu-se de functia load_bdf. La inceput retine in
//a->font_before fontul curent si la sfarsit retine fontul final dupa comanda,
//afisand mesajul de incarcare si adaugand la stiva undo_stack comanda. La
//inceput se reseteaza si stiva redo_stack.
void font_command(font **current_font, stack *undo_stack, stack *redo_stack)
{
	free_stack(redo_stack);

	action *a = malloc(sizeof(action));
	a->type = cmd_font;
	a->img_before = NULL;
	a->img_after = NULL;
	a->ls_before = NULL;
	a->ls_after = NULL;
	a->turt = NULL;
	a->typed_text = NULL;
	a->font_before = *current_font ? copy_font(*current_font) : NULL;

	char filename[128];
	scanf("%128s", filename);

	font *new_font = load_bdf(filename);
	strcpy(new_font->filename, filename);

	if (!new_font) {
		printf("Failed to load %s\n", filename);
		free_font(a->font_before);
		free(a);
		return;
	}

	if (*current_font)
		free_font(*current_font);

	*current_font = new_font;
	a->font_after = copy_font(new_font);
	printf("Loaded %s (bitmap font %s)\n", filename, new_font->name);
	push(undo_stack, a);
}

//Functia draw_text porneste de la pozitia x, y data si parcurge fiecare
//caracter din text, cautand glifa corespunzatoarein font, dupa codepoint.
//Daca nu gaseste glifa, avanseaza cursorul cu latimea glifei implicite. Daca
//gaseste glifa: calculeaza pozitia reala unde trebuie desenata glifa (gx, gy),
//tinand cont de offsey-urile din bdf, parcurge bitmap-ul glifei si pentru
//fiecare pixel 1 calculeaza pozitia in imaginesi deseneaza pixelul cu
//culoarea (r, g, b). Dupa fiecare caracter, muta cursorul la dreapta cu
//gl->dwidth.
void draw_text(ppm *img, font *f, int x, int y, char *text,
			   unsigned char r, unsigned char g, unsigned char b)
{
	int cursor_x = x;
	int cursor_y = y;

	for (int i = 0; text[i] != '\0'; i++) {
		int code = (unsigned char)text[i];
		glyph *gl = NULL;

		for (int j = 0; j < f->glyph_count; j++) {
			if (f->glyphs[j]->codepoint == code) {
				gl = f->glyphs[j];
				break;
			}
		}

		if (!gl) {
			cursor_x += f->glyphs[0]->dwidth;
			continue;
		}

		int gx = cursor_x + gl->xoff;
		int gy = cursor_y + gl->yoff;

		for (int row = 0; row < gl->height; row++)
			for (int col = 0; col < gl->width; col++) {
				if (!gl->bitmap[row * gl->width + col])
					continue;

				int lx = gx + col;
				int ly = gy + (gl->height - 1 - row);
				int px = lx;
				int py = (img->height - 1) - ly;

				if (px < 0 || px >= img->width || py < 0 || py >= img->height)
					continue;

				draw_pixel(img, px, py, r, g, b);
			}

		cursor_x += gl->dwidth;
	}
}

//Functia type_command tipareste text in imaginea curenta. Initial, slaveaza
//imaginea curenta in img_before apoi citeste textul ce urmeaza sa fie tiparit
//intre ghilimele, coordonatele si culoarea. Dupa apeleaza draw_text pentru a
//tipari textul, actualizeaza final_ppm cu noua imagine si salveaza imaginea
//dupa comanda in img_after. Afiseaza mesajul de tiparire si pune comanda in
//stiva undo_stack. La inceput reseteaza stiva redo_stack.
void type_command(font *current_font, ppm **current_ppm, ppm **final_ppm,
				  stack *undo_stack, stack *redo_stack)
{
	if (!*current_ppm) {
		printf("No image loaded\n");
		return;
	}

	if (!current_font) {
		printf("No font loaded\n");
		return;
	}

	free_stack(redo_stack);

	action *a = malloc(sizeof(action));
	a->type = cmd_type;
	a->ls_before = NULL;
	a->ls_after = NULL;
	a->font_before = NULL;
	a->font_after = NULL;
	a->turt = NULL;
	a->img_before = copy_ppm(*current_ppm);

	int c;
	do {
		c = getchar();
	} while (c == ' ' || c == '\t' || c == '\n');

	if (c != '"') {
		free(a);
		return;
	}

	char text[512];
	int idx = 0;
	while ((c = getchar()) != EOF && c != '"' && idx < 511) {
		text[idx++] = (char)c;
	}

	text[idx] = '\0';
	if (scanf("%d %d %d %d %d", &a->type_x, &a->type_y, &a->type_r,
			  &a->type_g, &a->type_b) != 5) {
		free(a);
		return;
	}

	a->typed_text = malloc(strlen(text) + 1);
	strcpy(a->typed_text, text);

	draw_text(*current_ppm, current_font, a->type_x, a->type_y, a->typed_text,
			  a->type_r, a->type_g, a->type_b);
	a->img_after = copy_ppm(*current_ppm);

	if (*final_ppm)
		free_ppm(*final_ppm);

	*final_ppm = copy_ppm(*current_ppm);
	printf("Text written\n");
	push(undo_stack, a);
}

//Functia get_bit returneaza bitul cu indexul i din bufferul de octeti.
//Gaseste byte-ul in care se afla bitul, ii muta pozitia pe pozitia 0 si apoi
//il extrage.
int get_bit(unsigned char *data, int i)
{
	return ((data[(i) / 8] >> (7 - ((i) % 8))) & 1);
}

//Functia bitcheck_command scaneaza fiecare bit din imagine si cauta un anumit
//pattern de 4 biti. Initial calculeaza numarul total de bytes (width * height
//* 3) si numarul total de biti (bytes * 8). Parcurge toti bitii in grupuri
//de cate 4, compara cu cele doua pattern-uri (0010 si 1101) si daca il gaseste
//considera bitul problematic pe pozitia i + 2. Pentru el, calculeaza in ce
//byte se afla, in ce pixel, in ce canal si coordonatele (x, y) ale pixelului
//in imagine. Apoi, ia valorile actuale R, G, B si construieste o masca pentru
//bitul respectiv. Apoi incearca sa vada ce s-ar intampla daca acel bit ar fi
//inversat. Dupa afiseaza un mesaj de warning cu pixelul si culoarea gresita.
void bitcheck_command(ppm *img)
{
	if (!img) {
		printf("No image loaded\n");
		return;
	}

	int width  = img->width;
	int height = img->height;
	unsigned char *data = img->pixels;
	int total_bytes = width * height * 3;
	int total_bits  = total_bytes * 8;

	for (int i = 0; i + 3 < total_bits; i++) {
		int b0 = get_bit(data, i);
		int b1 = get_bit(data, i + 1);
		int b2 = get_bit(data, i + 2);
		int b3 = get_bit(data, i + 3);

		if (!((b0 == 0 && b1 == 0 && b2 == 1 && b3 == 0) ||
			  (b0 == 1 && b1 == 1 && b2 == 0 && b3 == 1)))
			continue;

		int err_bit = i + 2;
		int byte_index = err_bit / 8;
		int bit_in_byte = err_bit % 8;
		int pixel_index = byte_index / 3;
		int channel = byte_index % 3;
		int row_topdown = pixel_index / width;
		int col = pixel_index % width;
		int x = col;
		int y = height - 1 - row_topdown;
	
		unsigned char R = data[pixel_index * 3 + 0];
		unsigned char G = data[pixel_index * 3 + 1];
		unsigned char B = data[pixel_index * 3 + 2];
		unsigned char mask = (unsigned char)(1u << (7 - bit_in_byte));
		unsigned char R2 = R, G2 = G, B2 = B;

		if (channel == 0) {
			R2 ^= mask;
		} else {
			if (channel == 1) {
				G2 ^= mask;
			} else {
				if (channel == 2)
					B2 ^= mask;
			}
		}

		printf("Warning: pixel at (%d, %d) may be read as (%d, %d, %d)\n",
			   x, y, R2, G2, B2);
	}
}

int main(void)
{
	char command[16];
	stack undo_stack = {.top = -1};
	stack redo_stack = {.top = -1};

	lsystem *current_ls = NULL;
	ppm *current_ppm = NULL;
	ppm *final_ppm = NULL;
	font *current_font = NULL;

	while (1) {
		scanf("%15s", command);

		if (strcmp(command, "EXIT") == 0)
			break;

		if (strcmp(command, "LSYSTEM") == 0)
			lsystem_command(&current_ls, &undo_stack, &redo_stack);

		if (strcmp(command, "DERIVE") == 0)
			derive_command(current_ls, &redo_stack);

		if (strcmp(command, "UNDO") == 0)
			undo(&current_ls, &current_ppm, &final_ppm, &current_font,
				 &undo_stack, &redo_stack);

		if (strcmp(command, "REDO") == 0)
			redo(&current_ls, &current_ppm, &final_ppm, &current_font,
				 &undo_stack, &redo_stack);

		if (strcmp(command, "LOAD") == 0)
			load_command(&current_ppm, &undo_stack, &redo_stack);

		if (strcmp(command, "TURTLE") == 0)
			turtle_command(current_ls, &current_ppm, &final_ppm, &undo_stack,
						   &redo_stack);

		if (strcmp(command, "SAVE") == 0)
			save_command(final_ppm);

		if (strcmp(command, "FONT") == 0)

			font_command(&current_font, &undo_stack, &redo_stack);
		if (strcmp(command, "TYPE") == 0)

			type_command(current_font, &current_ppm, &final_ppm, &undo_stack,
						 &redo_stack);

		if (strcmp(command, "BITCHECK") == 0)
			bitcheck_command(current_ppm);
	}
	if (current_ls)
		free_lsystem(current_ls);

	if (current_ppm)
		free_ppm(current_ppm);

	if (final_ppm)
		free_ppm(final_ppm);

	if (current_font)
		free_font(current_font);

	free_stack(&undo_stack);
	free_stack(&redo_stack);

	return 0;
}
