
#include "vdio.h"
#include <string>
int main(int argc, char* argv[])
{
	const char* s;
	if (argc > 1) s = argv[1];
	else s = "dead.bmp";
	game_life gl(s);
	int n;
	if (argc > 2) n = std::stoi(argv[2]);
	else n = 100;
	gl.generation(n);
	return 0;
}
