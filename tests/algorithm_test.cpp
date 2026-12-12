#include <map>
#include <list>
#include <unordered_map>
#include <chrono>
#include <iostream>
int main(){auto start=std::chrono::steady_clock::now();std::map<int,int> index;for(int i=0;i<100000;++i)index.emplace(i*2,i);auto a=index.lower_bound(101),b=index.upper_bound(109);int count=0;for(;a!=b;++a)++count;std::cout<<"Ordered range benchmark us: "<<std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-start).count()<<'\n';return count!=4;}