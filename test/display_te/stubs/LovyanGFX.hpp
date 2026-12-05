#pragma once
#include <vector>
namespace lgfx {
struct LGFX_Device {
    std::vector<unsigned> commands,data;
    void startWrite(){} void endWrite(){}
    void writeCommand(unsigned c){commands.push_back(c);}
    void writeData(unsigned d){data.push_back(d);}
};
}
