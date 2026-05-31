#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>

enum Type {
	TEXT,
	STRONG,
	HEADER,
	DOCUMENT,
	PARAGRAPH,
	ITALIC,
	STRONGITALIC
};

typedef struct Node {
	enum Type type;
	struct Node* parent;
	struct Node* first_child;
	struct Node* last_child;
	struct Node* next;
	struct Node* prev;
	char* text;
	int level;
} Node;

int add_node(Node* new_node, Node* target) {
	if(!target->first_child) {
		new_node->parent = target;
		target->first_child = new_node;
		target->last_child = new_node;
		return 0;
	}
	target->last_child->next = new_node;
	new_node->prev = target->last_child;
	new_node->parent = target;
	target->last_child = new_node;
	return 0;
}

int unlink_node(Node* node) {
	if(node->prev)
		node->prev->next = node->next;
	if(node->next)
		node->next->prev = node->prev;
	node->parent = NULL;
	node->next = NULL;
	node->prev = NULL;
	return 0;
}

void handle_line(Node* root, const char* line, size_t len) {
	if (len == 0) return;
	if (line[len - 1] == '\r')
		len--;
	if (len == 0) return;
	Node* node = calloc(1, sizeof(Node));
	switch(line[0]) {
		case '#': {
			int level = 0;
			while(line[level] == '#') {
				level++;
			}
			node->level = level;
			node->type = HEADER;
			node->text = strndup(line + level + 1, len - level - 1);
			break;
		}
		default: {
			node->type = PARAGRAPH;
			node->text = strndup(line, len);
			break;
		}
	}
	add_node(node, root);
	return;
}

typedef struct Delim {
	int level;
	const char* pos;
	bool isClose;
} Delim;

typedef struct Stack {
	Delim items[64];
	int i;
} Stack;

Stack* create_stack() {
	Stack* stack = calloc(1, sizeof(Stack));
	stack->i = 0;
	return stack;
}

void push_stack(Stack *stack, Delim* delim) {
	stack->items[stack->i] = *delim;
	stack->i++;
}

Delim pop_stack(Stack *stack) {
	return stack->items[--stack->i];
}

bool isClose2 = true;
bool is_closer2(const char *p) {
	isClose2 = !isClose2;
    return isClose2;
}
bool isClose1 = true;
bool is_closer1(const char *p) {
	isClose1 = !isClose1;
    return isClose1;
}
bool isClose3 = true;
bool is_closer3(const char *p) {
	isClose3 = !isClose3;
    return isClose3;
}
void handle_text(Node *target, const char *text, size_t len) {
    if (len == 0) return;
    Stack *stack = create_stack();
    int level = 0;
    const char *p = text;

    while (*p) {
        if (*p == '*') {
            level++;

        } else if (level > 0) {
            switch(level) {
				case 1: {
					Delim d;
            		d.pos = p - level;
            		d.level = level;
            		d.isClose = is_closer1(p - level);
            		push_stack(stack, &d);
            		level = 0;
					break;
				}
				case 2: {
					Delim d;
            		d.pos = p - level;
            		d.level = level;
            		d.isClose = is_closer2(p - level);
            		push_stack(stack, &d);
            		level = 0;
					break;
				}
				case 3: {
					Delim d;
            		d.pos = p - level;
            		d.level = level;
            		d.isClose = is_closer3(p - level);
            		push_stack(stack, &d);
            		level = 0;
					break;
				}
			}
        }
        p++;
    }

    if (level > 0) {
        Delim d;
        d.pos = p - level;
        d.level = level;
        d.isClose = true;
        push_stack(stack, &d);
    }

    Node *parent = target;
    const char *last = text;

    for (size_t i = 0; i < stack->i; i++) {
        Delim *d = &stack->items[i];
        if (last < d->pos) {
            Node *t = calloc(1, sizeof(Node));
            t->type = TEXT;
            t->text = strndup(last, d->pos - last);
            add_node(t, parent);
        }

        if (!d->isClose) {
            Node *n = calloc(1, sizeof(Node));
            n->type = (d->level == 2) ? STRONG : ITALIC;
            add_node(n, parent);
			parent=n;
        } else {
            parent = parent->parent;
        }

        last = d->pos + d->level;
    }

    Node *t = calloc(1, sizeof(Node));
    t->text = strndup(last, text + len - last);
    add_node(t, target);

    free(stack);
}

Node* block_parse(char* text) {
	Node* root = calloc(1, sizeof(Node));
	root->type = DOCUMENT;
	const char* p = text;
	const char* start = text;
	
	while(*p) {
		if(*p == '\n') {
			handle_line(root, start, p - start);
			start = p + 1;
		}
		p++;
	}


	if(p != start) {
		handle_line(root, start, p - start);
	}

	return root;
}

Node* inline_parse(Node* node) {
	if(!node->first_child) return node;
	for (Node *n = node->first_child; n; n = n->next)
	{
		if(!n->text) break;
    	handle_text(n, n->text, strlen(n->text));
	}
	return node;
}

int render(Node* node) {
	return 0;
}

void printn(Node *node, int depth) {
    if (!node) return;

    for (int i = 0; i < depth; i++)
        printf("  ");

    switch (node->type) {
        case DOCUMENT:
            printf("DOCUMENT\n");
            break;

        case HEADER:
            printf("HEADER(%d): %s\n", node->level, node->text ? node->text : "");
            break;

        case PARAGRAPH:
            printf("PARAGRAPH: %s\n", node->text ? node->text : "");
            break;

        case TEXT:
            printf("TEXT: %s\n", node->text ? node->text : "");
            break;

        case STRONG:
            printf("STRONG: %s\n", node->text ? node->text : "");
            break;

        default:
            printf("UNKNOWN\n");
            break;
    }

    for (Node *c = node->first_child; c; c = c->next)
        printn(c, depth + 1);
}

int main(int argc, char* argv[]) {
	assert(argc > 1);
	FILE *f = fopen(argv[1], "r");
	fseek(f, 0 , SEEK_END);
	long len = ftell(f);
	rewind(f);
	char *buf = malloc(len + 1);
	fread(buf, 1, len, f);
	buf[len] = '\0';
	
	printn(inline_parse(block_parse(buf)), 2);
	fclose(f);
	return 0;
}


