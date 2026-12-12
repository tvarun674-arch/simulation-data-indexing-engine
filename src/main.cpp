#include <algorithm>
#include <iostream>
#include <unordered_map>
#include <vector>
#include <chrono>
using Index=std::unordered_map<int,std::vector<long long>>;
int main(int argc,char**argv){Index index;int n=argc>1?100:1000000;auto start=std::chrono::steady_clock::now();for(int i=0;i<n;++i)index[i%100].push_back(i);auto& v=index.at(0);auto p=std::lower_bound(v.begin(),v.end(),50);if(argc>1)return p!=v.end();std::cout<<"Events "<<n<<" build ms "<<std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count()<<"\n";}