#include <fstream>

// The push service runs it as "push-helper INFILE OUTFILE"; Sailslack posts complete notifications, so copy them
int main(int argc, char* argv[])
{
    if (argc != 3)
        return 1;
    std::ifstream in(argv[1]);
    std::ofstream out(argv[2]);
    out << in.rdbuf();
    return out.good() ? 0 : 1;
}
