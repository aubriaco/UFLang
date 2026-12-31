#include <fstream>

int main()
{
    std::ofstream file("fixture.bin", std::ios::binary | std::ios::trunc);
    const char text[] = "alpha\0beta\0";
    const int integer = -12345;
    const float floating = 12.5f;
    file.write(text, sizeof(text) - 1);
    file.write(reinterpret_cast<const char*>(&integer), sizeof(integer));
    file.write(reinterpret_cast<const char*>(&floating), sizeof(floating));
    file.close();
    return file ? 0 : 1;
}
