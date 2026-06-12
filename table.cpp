#include "table.h"
#include <cstddef>
#include <vector>
#include <cmath>
#include "constants.h"

void RadSineLookUpTable(std::vector<float>& sineTable, int tableSize){
   
    sineTable.clear();
    sineTable.resize(tableSize);

    for(int index = 0; index < tableSize; index++){

        float phase = (static_cast<float>(index) / tableSize) * two_pi;
        sineTable[index]= std::sin(phase);        
    }
}

float tanhApproximate(float x){
    //使用双曲正切函数的近似公式
    if (x < -3.0f) x = -1.0f;
    if (x > 3.0f) x = 1.0f;
    return x = x * (27.0f + x * x) / (27.0f + 9.0f * x * x);
}

void CosLookUpTable(std::vector<float>& cosTable, int tableSize){
    
    cosTable.clear();
   
    cosTable.resize(tableSize);

    for(int index = 0; index < tableSize; index++){

        float phase = (static_cast<float>(index) / tableSize) * two_pi;
        cosTable[index]= std::cos(phase);        
    }
}

void setHannWindow(std::vector<float> &table){
    if(table.empty()) table.resize(bufferSize);
    size_t size = table.size();
    
    for(size_t index = 0; index < size; index++){
        table[index] = 0.5f - 0.5f * std::cos(two_pi * index / (size - 1));
    }
}

std::vector<float> setReverseTable(std::vector<float>& table){

    std::vector<float> reverseTable;
    size_t size = table.size();
    reverseTable.resize(size);

    for(size_t index = 0; index < size; index++){
        reverseTable[index] = table[size - 1 - index];
    }
    return reverseTable;
}