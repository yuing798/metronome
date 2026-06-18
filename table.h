#pragma once
//这里定义所有的查表类函数

#include <vector>
void RadSineLookUpTable(std::vector<float>& sineTable, int tableSize);

float tanhApproximate(float x);

//创建cos余弦表
void CosLookUpTable(std::vector<float>& cosTable, int tableSize);

//以下查询表的x索引皆为0~1，窗函数的y轴限额也为0~1
void setHannWindow(std::vector<float>& table);

std::vector<float> setReverseTable(std::vector<float>& table);//将一个表进行反转