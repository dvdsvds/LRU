#include <lru/lru.hpp>
#include <iostream>

using namespace std;

void print_get(LRU<int, std::string>& lru, int key) {
    auto r = lru.get(key);
    cout << "get(" << key << ")" << endl;
    if (r) cout << *r;
    else cout << "없음";
    cout << endl;
}

int main() {
    LRU<std::string, int> visits(3);
    visits.put("home", 5); 
    visits.put("about", 3); 
    auto v = visits.get("home");
    if (v) cout << *v << endl;
    else cout << "없음" << endl;
    return 0;
}
