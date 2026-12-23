#pragma once

#include "runtime/Box.h"
#include "runtime/Exceptions.h"
#include "runtime/Functional.h"

namespace runtime {

template<class T> class Stream;

template<class T> class Iterator : public Object {
public:
	virtual bool hasNext() = 0;
	virtual T next() = 0;
	virtual void remove() { throw new UnsupportedOperationException(); }
};

struct IteratorEnd {};

/** Lets a range based for loop walk through a collection. */
template<class T> class IteratorRange {
	Iterator<T>* iterator;

public:
	explicit IteratorRange(Iterator<T>* iterator) : iterator(iterator) {}
	bool operator!=(IteratorEnd) const { return iterator->hasNext(); }
	void operator++() {}
	T operator*() const { return iterator->next(); }
};

template<class T> class Iterable : public Object {
public:
	using Element = T;

	virtual Iterator<T>* iterator() = 0;
	IteratorRange<T> begin() { return IteratorRange<T>(iterator()); }
	IteratorEnd end() { return {}; }
	void forEach(Consumer<T>* action) {
		for (T value : *this) action->accept(value);
	}

	template<class F, class Base = Iterable> class Lambda : public Base {
		F function;

	public:
		explicit Lambda(F function) : function(function) {}
		Iterator<T>* iterator() override { return function(); }
	};
};

template<class T> class ArrayList;

template<class T> class Collection : public Iterable<T> {
public:
	virtual int size() = 0;
	virtual bool add(T value) = 0;
	virtual void clear() = 0;
	virtual bool contains(T value) {
		for (T element : *this)
			if (equalsOf(element, value)) return true;
		return false;
	}
	virtual bool removeElement(T value) {
		for (Iterator<T>* i = this->iterator(); i->hasNext();) {
			if (equalsOf(i->next(), value)) {
				i->remove();
				return true;
			}
		}
		return false;
	}
	/** An element of another class is never found. */
	template<class U> requires(std::is_pointer_v<T> && !std::is_convertible_v<U*, T>) bool removeElement(U* value) {
		T element = dynamic_cast<T>(value);
		return element && removeElement(element);
	}
	template<class U> requires(std::is_pointer_v<T> && !std::is_convertible_v<U*, T>) bool contains(U* value) {
		T element = dynamic_cast<T>(value);
		return element && contains(element);
	}
	bool isEmpty() { return size() == 0; }
	template<class U> bool addAll(U* values) {
		if (static_cast<Object*>(values) == static_cast<Object*>(this)) return addAll(new ArrayList<T>(static_cast<Iterable<T>*>(this)));
		bool changed = false;
		for (auto value : *values)
			if (add(value)) changed = true;
		return changed;
	}
	template<class U> bool containsAll(U* values) {
		for (auto value : *values)
			if (!contains(value)) return false;
		return true;
	}
	bool removeIf(Predicate<T>* filter) {
		bool changed = false;
		for (Iterator<T>* i = this->iterator(); i->hasNext();) {
			if (filter->test(i->next())) {
				i->remove();
				changed = true;
			}
		}
		return changed;
	}
	Array<T> toArray() {
		Array<T> result(size());
		int i = 0;
		for (T value : *this) result[i++] = value;
		return result;
	}
	/** The given array only selects the type of the elements. */
	template<class U> Array<U> toArray(const Array<U>&) {
		Array<U> result(size());
		int i = 0;
		for (T value : *this) {
			if constexpr (std::is_pointer_v<U> && std::is_pointer_v<T>) result[i++] = cast<std::remove_pointer_t<U>>(value);
			else result[i++] = value;
		}
		return result;
	}
	Stream<T>* stream();
	String toString() override {
		String text = u"["_s;
		bool first = true;
		for (T value : *this) {
			if (!first) text += u", "_s;
			text += str(value);
			first = false;
		}
		return text + u"]"_s;
	}
};

template<class T> class List : public Collection<T> {
public:
	using Collection<T>::add;
	using Collection<T>::addAll;
	virtual T get(int index) = 0;
	virtual T set(int index, T value) = 0;
	virtual void add(int index, T value) = 0;
	virtual T remove(int index) = 0;
	virtual void sort(Comparator<T>* comparator) = 0;
	template<class U> bool addAll(int index, U* values) {
		for (auto value : *values) add(index++, value);
		return true;
	}
	int indexOf(T value) {
		for (int i = 0; i < this->size(); i++)
			if (equalsOf(get(i), value)) return i;
		return -1;
	}
	ArrayList<T>* subList(int from, int to);
	bool equals(Object* other) override {
		auto* list = dynamic_cast<List<T>*>(other);
		if (!list || list->size() != this->size()) return false;
		for (int i = 0; i < this->size(); i++)
			if (!equalsOf(get(i), list->get(i))) return false;
		return true;
	}
	int hashCode() override {
		int hash = 1;
		for (int i = 0; i < this->size(); i++) hash = 31 * hash + hashOf(get(i));
		return hash;
	}
};

/** A list backed by an array that grows on demand. */
template<class T> class ArrayList : public List<T> {
	Array<T> elements { nullptr };
	int count = 0;

	void check(int index, int limit) {
		if (index < 0 || index >= limit) throwIndexOutOfBounds(index, count);
	}
	void grow(int capacity) {
		if (elements != nullptr && capacity <= elements.length) return;
		int length = elements == nullptr ? 10 : elements.length + (elements.length >> 1) + 1;
		Array<T> larger(length > capacity ? length : capacity);
		for (int i = 0; i < count; i++) larger[i] = elements[i];
		elements = larger;
	}

	class ListIterator : public Iterator<T> {
		ArrayList* list;
		int index = 0;

	public:
		explicit ListIterator(ArrayList* list) : list(list) {}
		bool hasNext() override { return index < list->count; }
		T next() override { return list->get(index++); }
		void remove() override { list->remove(--index); }
	};

public:
	ArrayList() = default;
	explicit ArrayList(int capacity) { grow(capacity); }
	template<class U> explicit ArrayList(Iterable<U>* values) {
		for (auto value : *values) add(value);
	}
	explicit ArrayList(const Array<T>& values) {
		grow(values.length);
		for (const T& value : values) add(value);
	}

	using List<T>::add;
	int size() override { return count; }
	T get(int index) override {
		check(index, count);
		return elements[index];
	}
	T set(int index, T value) override {
		check(index, count);
		T old = elements[index];
		elements[index] = value;
		return old;
	}
	bool add(T value) override {
		grow(count + 1);
		elements[count++] = value;
		return true;
	}
	void add(int index, T value) override {
		check(index, count + 1);
		grow(count + 1);
		for (int i = count; i > index; i--) elements[i] = elements[i - 1];
		elements[index] = value;
		count++;
	}
	T remove(int index) override {
		check(index, count);
		T old = elements[index];
		for (int i = index; i < count - 1; i++) elements[i] = elements[i + 1];
		elements[--count] = T();
		return old;
	}
	void clear() override {
		for (int i = 0; i < count; i++) elements[i] = T();
		count = 0;
	}
	Iterator<T>* iterator() override { return new ListIterator(this); }
	/** A stable merge sort. */
	void sort(Comparator<T>* comparator) override {
		if (count < 2) return;
		Array<T> buffer(count);
		for (int width = 1; width < count; width *= 2) {
			for (int start = 0; start < count; start += 2 * width) {
				int middle = start + width < count ? start + width : count;
				int end = start + 2 * width < count ? start + 2 * width : count;
				int left = start, right = middle;
				for (int i = start; i < end; i++) {
					if (left < middle && (right >= end || comparator->compare(elements[left], elements[right]) <= 0)) buffer[i] = elements[left++];
					else buffer[i] = elements[right++];
				}
			}
			for (int i = 0; i < count; i++) elements[i] = buffer[i];
		}
	}
};

template<class T> ArrayList<T>* List<T>::subList(int from, int to) {
	auto* result = new ArrayList<T>();
	for (int i = from; i < to; i++) result->add(get(i));
	return result;
}

template<class T> using LinkedList = ArrayList<T>;

/** A last in, first out list, whose iteration starts from the bottom. */
template<class T> class Stack : public ArrayList<T> {
public:
	T push(T value) {
		this->add(value);
		return value;
	}
	T pop() { return this->remove(this->size() - 1); }
	T peek() { return this->get(this->size() - 1); }
	bool empty() { return this->size() == 0; }
};

/** A queue stored in a circular array. */
template<class T> class ArrayDeque : public Collection<T> {
	Array<T> elements { 16 };
	int head = 0, count = 0;

	class DequeIterator : public Iterator<T> {
		ArrayDeque* deque;
		int index = 0;

	public:
		explicit DequeIterator(ArrayDeque* deque) : deque(deque) {}
		bool hasNext() override { return index < deque->count; }
		T next() override { return deque->at(index++); }
	};

	T& at(int index) { return elements[(head + index) % elements.length]; }

public:
	ArrayDeque() : elements(16) {}
	int size() override { return count; }
	bool add(T value) override {
		if (count == elements.length) {
			Array<T> larger(count * 2);
			for (int i = 0; i < count; i++) larger[i] = at(i);
			elements = larger;
			head = 0;
		}
		at(count++) = value;
		return true;
	}
	void clear() override {
		while (count > 0) poll();
	}
	T peek() { return count == 0 ? T() : at(0); }
	T peekLast() { return count == 0 ? T() : at(count - 1); }
	T poll() {
		if (count == 0) return T();
		T value = at(0);
		at(0) = T();
		head = (head + 1) % elements.length;
		count--;
		return value;
	}
	T pop() { return poll(); }
	Iterator<T>* iterator() override { return new DequeIterator(this); }
};

template<class T> class Set : public Collection<T> {
public:
	bool equals(Object* other) override {
		auto* set = dynamic_cast<Set<T>*>(other);
		return set && set->size() == this->size() && this->containsAll(set);
	}
	int hashCode() override {
		int hash = 0;
		for (T value : *this) hash += hashOf(value);
		return hash;
	}
};

template<class K, class V> class MapEntry : public Object {
public:
	virtual K getKey() = 0;
	virtual V getValue() = 0;
	virtual V setValue(V value) = 0;
	bool equals(Object* other) override {
		auto* entry = dynamic_cast<MapEntry*>(other);
		return entry && equalsOf(getKey(), entry->getKey()) && equalsOf(getValue(), entry->getValue());
	}
	int hashCode() override { return hashOf(getKey()) ^ hashOf(getValue()); }
	String toString() override { return str(getKey()) + u"="_s + str(getValue()); }
};

template<class K, class V> class SimpleEntry : public MapEntry<K, V> {
	K key;
	V value;

public:
	SimpleEntry(K key, V value) : key(key), value(value) {}
	K getKey() override { return key; }
	V getValue() override { return value; }
	V setValue(V newValue) override {
		V old = value;
		value = newValue;
		return old;
	}
};

template<class K, class V> class Map : public Object {
	/** A live view of the keys, the values or the entries. */
	template<class E, E (*READ)(MapEntry<K, V>*)> class View : public Set<E> {
		Map* map;

		class ViewIterator : public Iterator<E> {
			Iterator<MapEntry<K, V>*>* entries;

		public:
			explicit ViewIterator(Iterator<MapEntry<K, V>*>* entries) : entries(entries) {}
			bool hasNext() override { return entries->hasNext(); }
			E next() override { return READ(entries->next()); }
			void remove() override { entries->remove(); }
		};

	public:
		explicit View(Map* map) : map(map) {}
		int size() override { return map->size(); }
		bool add(E) override { throw new UnsupportedOperationException(); }
		void clear() override { map->clear(); }
		bool contains(E value) override {
			if constexpr (std::is_same_v<E, K>)
				if (READ == &Map::readKey) return map->containsKey(value);
			return Set<E>::contains(value);
		}
		Iterator<E>* iterator() override { return new ViewIterator(map->entryIterator()); }
	};

	static K readKey(MapEntry<K, V>* entry) { return entry->getKey(); }
	static V readValue(MapEntry<K, V>* entry) { return entry->getValue(); }
	static MapEntry<K, V>* readEntry(MapEntry<K, V>* entry) { return entry; }

public:
	virtual int size() = 0;
	virtual MapEntry<K, V>* find(K key) = 0;
	virtual V put(K key, V value) = 0;
	virtual V remove(K key) = 0;
	virtual void clear() = 0;
	virtual Iterator<MapEntry<K, V>*>* entryIterator() = 0;

	bool isEmpty() { return size() == 0; }
	bool containsKey(K key) { return find(key) != nullptr; }
	V get(K key) {
		MapEntry<K, V>* entry = find(key);
		return entry ? entry->getValue() : V();
	}
	V getOrDefault(K key, V fallback) {
		MapEntry<K, V>* entry = find(key);
		return entry ? entry->getValue() : fallback;
	}
	/** Announces how many entries are about to be put. */
	virtual void expect(int) {}
	template<class M> void putAll(M* map) {
		expect(map->size());
		for (auto* entry : *map->entrySet()) put(entry->getKey(), entry->getValue());
	}
	Set<K>* keySet() { return new View<K, &Map::readKey>(this); }
	Collection<V>* values() { return new View<V, &Map::readValue>(this); }
	Set<MapEntry<K, V>*>* entrySet() { return new View<MapEntry<K, V>*, &Map::readEntry>(this); }
	void forEach(BiConsumer<K, V>* action) {
		for (auto* entry : *entrySet()) action->accept(entry->getKey(), entry->getValue());
	}

	bool equals(Object* other) override {
		auto* map = dynamic_cast<Map*>(other);
		if (!map || map->size() != size()) return false;
		for (auto* entry : *entrySet()) {
			MapEntry<K, V>* match = map->find(entry->getKey());
			if (!match || !equalsOf(match->getValue(), entry->getValue())) return false;
		}
		return true;
	}
	int hashCode() override {
		int hash = 0;
		for (auto* entry : *entrySet()) hash += entry->hashCode();
		return hash;
	}
	String toString() override {
		String text = u"{"_s;
		bool first = true;
		for (auto* entry : *entrySet()) {
			if (!first) text += u", "_s;
			text += entry->toString();
			first = false;
		}
		return text + u"}"_s;
	}
};

/**
 * A hash table that iterates in the same order as the one of the original game.
 */
template<class K, class V> class HashMap : public Map<K, V> {
	class Node : public SimpleEntry<K, V> {
	public:
		int hash;
		Node* next = nullptr;
		Node* before = nullptr; // Only used when the insertion order is kept.
		Node* after = nullptr;

		Node(int hash, K key, V value) : SimpleEntry<K, V>(key, value), hash(hash) {}
	};

	Array<Node*> table { nullptr };
	int count = 0;
	int capacity = 16;
	bool capacityGiven = false;
	Node* first = nullptr;
	Node* last = nullptr;

	class TableIterator : public Iterator<MapEntry<K, V>*> {
		HashMap* map;
		Node* following = nullptr;
		Node* current = nullptr;
		int index = 0;

		void advance() {
			if (map->linked()) {
				following = current ? current->after : map->first;
				return;
			}
			following = current ? current->next : nullptr;
			while (!following && map->table != nullptr && index < map->table.length) following = map->table[index++];
		}

	public:
		explicit TableIterator(HashMap* map) : map(map) { advance(); }
		bool hasNext() override { return following != nullptr; }
		MapEntry<K, V>* next() override {
			if (!following) throw new IllegalStateException(u"No such element"_s);
			current = following;
			advance();
			return current;
		}
		void remove() override { map->remove(current->getKey()); }
	};

	static int spread(const K& key) {
		unsigned hash = static_cast<unsigned>(hashOf(key));
		return static_cast<int>(hash ^ (hash >> 16));
	}
	void resize() {
		if (table == nullptr) {
			table = Array<Node*>(capacity);
			return;
		}
		Array<Node*> old = table;
		table = Array<Node*>(old.length * 2);
		Array<Node*> tails(table.length);
		for (Node* node : old) {
			while (node) {
				Node* next = node->next;
				int slot = node->hash & (table.length - 1);
				node->next = nullptr;
				if (tails[slot]) tails[slot]->next = node;
				else table[slot] = node;
				tails[slot] = node;
				node = next;
			}
		}
	}
	Node* findNode(const K& key) {
		if (table == nullptr) return nullptr;
		int hash = spread(key);
		for (Node* node = table[hash & (table.length - 1)]; node; node = node->next)
			if (node->hash == hash && equalsOf(node->getKey(), key)) return node;
		return nullptr;
	}

protected:
	virtual bool linked() { return false; }

public:
	HashMap() = default;
	explicit HashMap(int size) : capacityGiven(true) {
		capacity = 1;
		while (capacity < size) capacity *= 2;
	}
	template<class M> requires requires(M* m) { m->entrySet(); } explicit HashMap(M* map) { this->putAll(map); }
	void expect(int size) override {
		int wanted = static_cast<int>((static_cast<int64_t>(size) * 4 + 2) / 3);
		if (table == nullptr) {
			if (wanted <= capacity && capacityGiven) return;
			capacity = 1;
			while (capacity < wanted) capacity *= 2;
			capacityGiven = true;
		} else {
			while (size > table.length * 3 / 4) resize();
		}
	}

	int size() override { return count; }
	MapEntry<K, V>* find(K key) override { return findNode(key); }
	V put(K key, V value) override {
		if (table == nullptr) resize();
		if (Node* node = findNode(key)) return node->setValue(value);
		int hash = spread(key);
		Node* node = new Node(hash, key, value);
		Node** slot = &table[hash & (table.length - 1)];
		while (*slot) slot = &(*slot)->next;
		*slot = node;
		node->before = last;
		if (last) last->after = node;
		else first = node;
		last = node;
		if (++count > table.length * 3 / 4) resize();
		return V();
	}
	V remove(K key) override {
		if (table == nullptr) return V();
		int hash = spread(key);
		for (Node** slot = &table[hash & (table.length - 1)]; *slot; slot = &(*slot)->next) {
			Node* node = *slot;
			if (node->hash != hash || !equalsOf(node->getKey(), key)) continue;
			*slot = node->next;
			(node->before ? node->before->after : first) = node->after;
			(node->after ? node->after->before : last) = node->before;
			count--;
			return node->getValue();
		}
		return V();
	}
	V compute(K key, BiFunction<K, V, V>* function) {
		V value = function->apply(key, this->get(key));
		put(key, value);
		return value;
	}
	void clear() override {
		if (table != nullptr) table = Array<Node*>(table.length);
		count = 0;
		first = last = nullptr;
	}
	Iterator<MapEntry<K, V>*>* entryIterator() override { return new TableIterator(this); }
};

/** A hash table that iterates in the order of the insertions. */
template<class K, class V> class LinkedHashMap : public HashMap<K, V> {
public:
	using HashMap<K, V>::HashMap;

protected:
	bool linked() override { return true; }
};

/** A map sorted by a comparator. */
template<class K, class V> class TreeMap : public Map<K, V> {
	Comparator<K>* comparator;
	ArrayList<MapEntry<K, V>*>* entries = new ArrayList<MapEntry<K, V>*>();

	/** Returns the position of the key, or the complement of where it would be inserted. */
	int locate(K key) {
		int low = 0, high = entries->size() - 1;
		while (low <= high) {
			int middle = (low + high) / 2;
			int order = comparator->compare(entries->get(middle)->getKey(), key);
			if (order == 0) return middle;
			if (order < 0) low = middle + 1;
			else high = middle - 1;
		}
		return ~low;
	}

public:
	explicit TreeMap(Comparator<K>* comparator) : comparator(comparator) {}
	int size() override { return entries->size(); }
	MapEntry<K, V>* find(K key) override {
		int index = locate(key);
		return index < 0 ? nullptr : entries->get(index);
	}
	V put(K key, V value) override {
		int index = locate(key);
		if (index >= 0) return entries->get(index)->setValue(value);
		entries->add(~index, new SimpleEntry<K, V>(key, value));
		return V();
	}
	V remove(K key) override {
		int index = locate(key);
		return index < 0 ? V() : entries->remove(index)->getValue();
	}
	void clear() override { entries->clear(); }
	Iterator<MapEntry<K, V>*>* entryIterator() override { return entries->iterator(); }
};

template<class T> class HashSet : public Set<T> {
	HashMap<T, bool>* map;

public:
	HashSet() : map(new HashMap<T, bool>()) {}
	template<class U> explicit HashSet(Iterable<U>* values) {
		auto* collection = static_cast<Collection<U>*>(values);
		int size = static_cast<int>(static_cast<float>(collection->size()) / .75f) + 1;
		map = new HashMap<T, bool>(size > 16 ? size : 16);
		for (auto value : *values) add(value);
	}
	int size() override { return map->size(); }
	bool add(T value) override {
		if (map->containsKey(value)) return false;
		map->put(value, true);
		return true;
	}
	bool contains(T value) override { return map->containsKey(value); }
	bool removeElement(T value) override {
		if (!map->containsKey(value)) return false;
		map->remove(value);
		return true;
	}
	void clear() override { map->clear(); }
	Iterator<T>* iterator() override { return map->keySet()->iterator(); }
};

/** The game guards its shared sets by itself, so a common set is enough. */
class ConcurrentHashMap {
public:
	template<class T> static HashSet<T>* newKeySet() { return new HashSet<T>(); }
};

template<class T> class Optional : public Object {
	T value;
	bool present;

public:
	Optional() : value(), present(false) {}
	explicit Optional(T value) : value(value), present(true) {}
	bool isPresent() { return present; }
	T get() { return value; }
	T orElse(T other) { return present ? value : other; }
	void ifPresent(Consumer<T>* action) {
		if (present) action->accept(value);
	}
};

class OptionalLong : public Object {
	int64_t value = 0;
	bool present = false;

public:
	static OptionalLong* empty() { return new OptionalLong(); }
	static OptionalLong* of(int64_t value) {
		auto* result = new OptionalLong();
		result->value = value;
		result->present = true;
		return result;
	}
	int64_t orElse(int64_t other) { return present ? value : other; }
};

class Collectors {
public:
	struct ToList {};
	struct Joining { String separator; };
	template<class C> struct ToCollection { Supplier<C*>* supplier; };
	template<class T, class K, class V> struct ToMap { Function<T, K>* key; Function<T, V>* value; };

	static ToList toList() { return {}; }
	static Joining joining(const String& separator) { return { separator }; }
	template<class C> static ToCollection<C> toCollection(Supplier<C*>* supplier) { return { supplier }; }
	template<class T, class K, class V> static ToMap<T, K, V> toMap(Function<T, K>* key, Function<T, V>* value) { return { key, value }; }
};

/** A chain of operations over the elements of a collection. */
template<class T> class Stream : public Object {
	ArrayList<T>* values;

public:
	explicit Stream(ArrayList<T>* values) : values(values) {}
	template<class> friend class Stream;
	template<class... A> static Stream<T>* of(A... elements) { return new Stream<T>(new ArrayList<T>(Array<T> { elements... })); }
	static Stream<T>* of(const Array<T>& elements) { return new Stream<T>(new ArrayList<T>(elements)); }

	Stream* filter(Predicate<T>* predicate) {
		auto* result = new ArrayList<T>();
		for (T value : *values)
			if (predicate->test(value)) result->add(value);
		return new Stream(result);
	}
	template<class R> Stream<R>* map(Function<T, R>* function) {
		auto* result = new ArrayList<R>();
		for (T value : *values) result->add(function->apply(value));
		return new Stream<R>(result);
	}
	bool allMatch(Predicate<T>* predicate) {
		for (T value : *values)
			if (!predicate->test(value)) return false;
		return true;
	}
	bool anyMatch(Predicate<T>* predicate) {
		for (T value : *values)
			if (predicate->test(value)) return true;
		return false;
	}
	int64_t count() { return values->size(); }
	Iterator<T>* iterator() { return values->iterator(); }
	void forEach(Consumer<T>* action) { values->forEach(action); }
	Optional<T>* findFirst() { return values->isEmpty() ? new Optional<T>() : new Optional<T>(values->get(0)); }
	Optional<T>* findAny() { return findFirst(); }
	template<class R> Array<R> toArray(IntFunction<Array<R>>* generator) {
		Array<R> result = generator->apply(values->size());
		for (int i = 0; i < values->size(); i++) result[i] = values->get(i);
		return result;
	}
	List<T>* collect(Collectors::ToList) { return values; }
	String collect(Collectors::Joining joining) { return String::join(joining.separator, values); }
	template<class C> C* collect(Collectors::ToCollection<C> collector) {
		C* result = collector.supplier->get();
		result->addAll(values);
		return result;
	}
	template<class K, class V> Map<K, V>* collect(Collectors::ToMap<T, K, V> collector) {
		auto* result = new HashMap<K, V>();
		for (T value : *values) result->put(collector.key->apply(value), collector.value->apply(value));
		return result;
	}
};

/** A chain of operations over numbers. */
class IntStream : public Object {
	ArrayList<int>* values;

public:
	explicit IntStream(ArrayList<int>* values) : values(values) {}
	bool allMatch(IntPredicate* predicate) {
		for (int value : *values)
			if (!predicate->test(value)) return false;
		return true;
	}
};

template<class T> Stream<T>* Collection<T>::stream() { return new Stream<T>(new ArrayList<T>(static_cast<Iterable<T>*>(this))); }

template<class T> String str(const Array<T>& array) {
	return array == nullptr ? u"null"_s : (new ArrayList<T>(array))->toString();
}

template<class C> String String::join(const String& separator, C* parts) {
	String text = u""_s;
	bool first = true;
	for (auto part : *parts) {
		if (!first) text += separator;
		text += str(part);
		first = false;
	}
	return text;
}

class Collections {
public:
	template<class T> static List<T>* emptyList() { return new ArrayList<T>(); }
	template<class T> static List<T>* singletonList(T value) { return new ArrayList<T>(Array<T> { value }); }
	template<class C> static C* synchronizedSet(C* set) { return set; }
	template<class C> static C* unmodifiableSet(C* set) { return set; }
	template<class C> static C* unmodifiableList(C* list) { return list; }
	template<class L> static void reverse(L* list) {
		for (int i = 0, j = list->size() - 1; i < j; i++, j--) list->set(i, list->set(j, list->get(i)));
	}
};

class Arrays {
public:
	template<class T> static List<T>* asList(const Array<T>& values) { return new ArrayList<T>(values); }
	template<class T> static Stream<T>* stream(const Array<T>& values) { return Stream<T>::of(values); }
	template<class T> static Array<T> copyOf(const Array<T>& values, int length) { return copyOfRange(values, 0, length); }
	template<class T> static Array<T> copyOfRange(const Array<T>& values, int from, int to) {
		Array<T> result(to - from);
		for (int i = from; i < to && i < values.length; i++) result[i - from] = values[i];
		return result;
	}
	template<class T> static void fill(const Array<T>& values, T value) {
		for (T& element : values) element = value;
	}
	template<class T> static bool equals(const Array<T>& a, const Array<T>& b) {
		if (a.length != b.length) return false;
		for (int i = 0; i < a.length; i++)
			if (!equalsOf(a[i], b[i])) return false;
		return true;
	}
	template<class T> static String toString(const Array<T>& values) { return str(values); }
};

} // namespace runtime
