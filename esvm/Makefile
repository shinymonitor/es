linux_x11:
	gcc -o esvm main.c -Wall -Wextra -Werror -pedantic -Ofast -lX11 -lXext

linux_wayland: xdg-shell-client-protocol.h xdg-shell-client-protocol.c
	gcc -o esvm main.c xdg-shell-client-protocol.c -D_GNU_SOURCE -DPICOFB_WAYLAND -Wall -Wextra -Werror -pedantic -Ofast -lwayland-client

linux_fbdev:
	gcc -o esvm main.c -DPICOFB_FBDEV -Wall -Wextra -Werror -pedantic -Ofast

windows:
	gcc -o esvm main.c -Wall -Wextra -Werror -pedantic -Ofast -lgdi32 -luser32

other:
	gcc -o esvm main.c -Wall -Wextra -Werror -pedantic -Ofast -lSDL3

XDG_SHELL = $(shell pkg-config --variable=pkgdatadir wayland-protocols)/stable/xdg-shell/xdg-shell.xml
xdg-shell-client-protocol.h:
	wayland-scanner client-header $(XDG_SHELL) $@
xdg-shell-client-protocol.c:
	wayland-scanner private-code $(XDG_SHELL) $@