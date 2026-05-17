CC      = clang
TARGET  = eagle_simulator
SRCDIR  = src
OBJDIR  = build

SRCS    = $(SRCDIR)/main.c \
          $(SRCDIR)/list.c \
          $(SRCDIR)/bmp.c  \
          $(SRCDIR)/flight.c \
          $(SRCDIR)/thermal.c \
          $(SRCDIR)/render.c

OBJS    = $(patsubst $(SRCDIR)/%.c, $(OBJDIR)/%.o, $(SRCS))

CFLAGS  = -Wall -Wextra -Wpedantic \
          -Wno-deprecated-declarations \
          -std=c99 \
          -I$(SRCDIR)

LDFLAGS = -framework OpenGL -framework GLUT -lm

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

$(OBJDIR)/%.o: $(SRCDIR)/%.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR):
	mkdir -p $(OBJDIR)

run: all
	./$(TARGET)

clean:
	rm -rf $(OBJDIR) $(TARGET) \
	       data/therm_res.txt data/result.bmp data/path.txt
