linux_x11:
	gcc -o esvm main.c -Wall -Wextra -Werror -pedantic -Ofast -lX11 -lXext

linux_wayland:
	gcc -o esvm main.c -DPICOFB_WAYLAND -Wall -Wextra -Werror -pedantic -Ofast -lX11 -lXext

windows:
	gcc -o esvm main.c -Wall -Wextra -Werror -pedantic -Ofast -lgdi32 -luser32

other:
	gcc -o esvm main.c -Wall -Wextra -Werror -pedantic -Ofast -lSDL3