#include "umbra.hpp"
#include <charconv>
#include <fstream>
#include <iostream>
#include <string_view>

int number(std::string_view s) {
    int value=0;
    auto end=s.data()+s.size();
    auto result=std::from_chars(s.data(),end,value);
    if(result.ec!=std::errc() || result.ptr!=end)
        throw std::invalid_argument("expected an integer");
    return value;
}

int main(int argc, char** argv) {
    if (argc>6 || (argc>1 && std::string_view(argv[1])=="--help")) {
        std::cout<<"Usage: umbra [output.bmp [width [sample-grid [workers [bounces]]]]]\n";
        return argc>6?2:0;
    }
    try {
        umbra::Settings s;
        const char* path=argc>1?argv[1]:"eclipse.bmp";
        if(argc>2) s.width=number(argv[2]);
        if(argc>3) s.samples=number(argv[3]);
        if(argc>4) s.threads=number(argv[4]);
        if(argc>5) s.depth=number(argv[5]);
        auto pixels=umbra::render(umbra::Scene{},s);
        std::ofstream file(path,std::ios::binary);
        if(!file) throw std::runtime_error("cannot open output file");
        umbra::writeBmp(file,pixels,s);
        file.close();
        if(!file) throw std::runtime_error("unable to finish output file");
        std::cout<<s.width<<" x "<<s.height()<<" · "<<s.samples*s.samples
                 <<" rays per pixel · "<<path<<"\n";
    } catch(const std::exception& e) {
        std::cerr<<"umbra: "<<e.what()<<"\n";
        return 1;
    }
}
