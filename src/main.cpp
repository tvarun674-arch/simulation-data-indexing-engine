#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <future>
#include <iostream>
#include <list>
#include <map>
#include <mutex>
#include <numeric>
#include <stdexcept>
#include <unordered_map>
#include <vector>
#include <memory>
#include <sys/mman.h>
#include <unistd.h>
using namespace std;
struct Event{int64_t time;int signal;int value;};
struct Storage{int fd=-1;Event* p=nullptr;size_t n;explicit Storage(size_t count):n(count){if(!n)throw runtime_error("empty storage");char name[]="/tmp/eda-index-XXXXXX";fd=mkstemp(name);if(fd<0)throw runtime_error("mkstemp");unlink(name);if(ftruncate(fd,n*sizeof(Event))){close(fd);throw runtime_error("truncate");}void* m=mmap(nullptr,n*sizeof(Event),PROT_READ|PROT_WRITE,MAP_SHARED,fd,0);if(m==MAP_FAILED){close(fd);throw runtime_error("mmap");}p=static_cast<Event*>(m);}~Storage(){munmap(p,n*sizeof(Event));close(fd);}Storage(const Storage&)=delete;};
using Key=pair<int64_t,size_t>;
struct BPlus{struct Node{vector<Key> keys;vector<size_t> children;size_t next=SIZE_MAX;};vector<Node> nodes;size_t root=0;
 explicit BPlus(vector<Key> keys){sort(keys.begin(),keys.end());vector<size_t> layer;for(size_t i=0;i<keys.size();i+=128){Node n;n.keys.assign(keys.begin()+i,keys.begin()+min(keys.size(),i+128));if(!layer.empty())nodes[layer.back()].next=nodes.size();layer.push_back(nodes.size());nodes.push_back(move(n));}if(layer.empty()){nodes.emplace_back();return;}while(layer.size()>1){vector<size_t> next;for(size_t i=0;i<layer.size();i+=128){Node n;for(size_t j=i;j<min(layer.size(),i+128);++j){n.children.push_back(layer[j]);n.keys.push_back(nodes[layer[j]].keys.front());}next.push_back(nodes.size());nodes.push_back(move(n));}layer=move(next);}root=layer[0];}
 vector<size_t> range(int64_t lo,int64_t hi)const{vector<size_t> out;if(lo>hi)return out;Key k{lo,0};size_t i=root;while(!nodes[i].children.empty()){auto& n=nodes[i];auto it=upper_bound(n.keys.begin(),n.keys.end(),k);i=n.children[it==n.keys.begin()?0:size_t(it-n.keys.begin()-1)];}while(i!=SIZE_MAX){auto& n=nodes[i];for(auto it=lower_bound(n.keys.begin(),n.keys.end(),k);it!=n.keys.end();++it){if(it->first>hi)return out;out.push_back(it->second);}i=n.next;}return out;}
};
struct Interval{int64_t lo,hi;size_t id;};
struct IntervalTree{struct Node{Interval v;int64_t maxhi;int left=-1,right=-1;};vector<Node> nodes;int root=-1;int build(const vector<Interval>& v,size_t a,size_t b){if(a==b)return -1;size_t m=a+(b-a)/2;int i=nodes.size();nodes.push_back({v[m],v[m].hi});int l=build(v,a,m),r=build(v,m+1,b);nodes[i].left=l;nodes[i].right=r;for(int j:{l,r})if(j>=0)nodes[i].maxhi=max(nodes[i].maxhi,nodes[j].maxhi);return i;}explicit IntervalTree(vector<Interval> v){sort(v.begin(),v.end(),[](auto a,auto b){return a.lo<b.lo;});root=build(v,0,v.size());}void visit(int i,int64_t a,int64_t b,vector<size_t>& out)const{if(i<0||nodes[i].maxhi<a)return;auto& n=nodes[i];visit(n.left,a,b,out);if(n.v.lo<=b&&n.v.hi>=a)out.push_back(n.v.id);if(n.v.lo<=b)visit(n.right,a,b,out);}vector<size_t> query(int64_t a,int64_t b)const{vector<size_t> out;if(a<=b)visit(root,a,b,out);return out;}};
struct Cache{using Q=pair<int64_t,int64_t>;size_t capacity;mutex lock;list<pair<Q,vector<size_t>>> items;map<Q,decltype(items.begin())> lookup;size_t hits=0;explicit Cache(size_t c):capacity(c){}vector<size_t> query(const BPlus& tree,Q q){lock_guard<mutex> guard(lock);auto it=lookup.find(q);if(it!=lookup.end()){++hits;items.splice(items.begin(),items,it->second);return it->second->second;}auto result=tree.range(q.first,q.second);if(capacity){items.push_front({q,result});lookup[q]=items.begin();if(items.size()>capacity){lookup.erase(items.back().first);items.pop_back();}}return result;}};
struct Index{Storage storage;unordered_map<int,vector<size_t>> hash;unique_ptr<BPlus> tree;unique_ptr<IntervalTree> intervals;explicit Index(size_t n):storage(n){vector<Key> keys;vector<Interval> spans;keys.reserve(n);spans.reserve(n);for(size_t i=0;i<n;++i){int64_t t=i/2;storage.p[i]={t,int(i%1000),int(i%4)};hash[storage.p[i].signal].push_back(i);keys.push_back({t,i});spans.push_back({t,t+int64_t(i%7),i});}tree=make_unique<BPlus>(move(keys));intervals=make_unique<IntervalTree>(move(spans));}};
int test(){Index x(40000);for(int a:{0,63,64,8191,8192,19999,20000}){auto r=x.tree->range(a,a);size_t expected=a<20000?2:0;if(r.size()!=expected)return 1;for(auto i:r)if(x.storage.p[i].time!=a)return 2;}if(!x.tree->range(9,8).empty()||x.hash.at(0).size()!=40)return 3;auto r=x.intervals->query(63,66);sort(r.begin(),r.end());vector<size_t> expected;for(size_t i=0;i<x.storage.n;++i)if(x.storage.p[i].time<=66&&x.storage.p[i].time+int64_t(i%7)>=63)expected.push_back(i);if(r!=expected)return 4;Cache c(2);auto a=c.query(*x.tree,{1,2});if(c.query(*x.tree,{1,2})!=a||c.hits!=1)return 5;c.query(*x.tree,{3,4});c.query(*x.tree,{5,6});if(c.lookup.count({1,2}))return 6;vector<future<size_t>> jobs;for(int i=0;i<4;++i)jobs.push_back(async(launch::async,[&]{return x.tree->range(100,199).size();}));for(auto& j:jobs)if(j.get()!=200)return 7;BPlus empty({});if(!empty.range(0,1).empty())return 8;return 0;}
int main(int argc,char**argv){if(argc>1&&string(argv[1])=="--test")return test();auto a=chrono::steady_clock::now();Index x(1000000);auto b=chrono::steady_clock::now();vector<future<size_t>> jobs;for(int w=0;w<4;++w)jobs.push_back(async(launch::async,[&,w]{size_t sum=0;for(int i=0;i<25000;++i){int t=(i*17+w)%499990;sum+=x.tree->range(t,t+9).size();}return sum;}));size_t total=0;for(auto& j:jobs)total+=j.get();auto c=chrono::steady_clock::now();cout<<"events,queries,workers,build_ms,query_ms,matched\n"<<x.storage.n<<",100000,4,"<<chrono::duration_cast<chrono::milliseconds>(b-a).count()<<","<<chrono::duration_cast<chrono::milliseconds>(c-b).count()<<","<<total<<"\n";return total!=2000000;}
