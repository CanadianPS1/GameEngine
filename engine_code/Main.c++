#include <cstdlib>
#include <iostream>
#include "EngineMain.hpp"
int main(){
    engine::EngineMain app{};
    try{
        app.run();
    }catch(const std::exception &e){
        std::cerr<<e.what()<<std::endl;
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}