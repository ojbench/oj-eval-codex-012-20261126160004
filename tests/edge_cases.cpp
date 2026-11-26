#include "linked_hashmap.hpp"
#include <cassert>

struct CollisionHash {
    size_t operator()(int) const { return 0; }
};

int main() {
    using Map = sjtu::linked_hashmap<int, int, CollisionHash>;
    Map map, other;
    map[0] = 7;
    auto saved = map.begin();
    for (int i = 1; i < 1000; ++i) map[i] = i;
    assert(saved == map.begin() && saved->second == 7);
    Map::const_iterator constant(saved);
    assert(constant == saved && saved == constant);
    assert(!(constant != saved) && !(saved != constant));
    assert(!map.insert(Map::value_type(0, 99)).second);
    assert(map.begin()->second == 7);
    for (int i = 1; i < 1000; i += 2) map.erase(map.find(i));
    int expected = 0;
    for (auto it = map.begin(); it != map.end(); ++it, expected += 2)
        assert(it->first == expected);
    assert(expected == 1000);
    auto back = map.end();
    for (int i = 998; i >= 0; i -= 2) assert((--back)->first == i);
    int caught = 0;
    try { --back; } catch (const sjtu::invalid_iterator &) { ++caught; }
    try { ++map.end(); } catch (const sjtu::invalid_iterator &) { ++caught; }
    try { map.erase(other.end()); } catch (const sjtu::invalid_iterator &) { ++caught; }
    other[1] = 1;
    try { map.erase(other.begin()); } catch (const sjtu::invalid_iterator &) { ++caught; }
    try { map.at(-1); } catch (const sjtu::index_out_of_bound &) { ++caught; }
    assert(caught == 5);
    other = map;
    other = other;
    Map copy(map);
    map.clear();
    assert(map.empty() && other.size() == 500 && copy.size() == 500);
    for (int i = 0; i < 1000; ++i) map[i] = -i;
    assert(other.at(2) == 2 && copy.at(2) == 2);
    const Map &view = copy;
    assert(view[0] == 7 && view.find(999) == view.cend());
}
