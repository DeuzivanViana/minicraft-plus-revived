#pragma once

#include <cstddef>
#include <cstdint>

namespace runtime {

class String;

/** Allocates memory that is released automatically once nothing points to it. */
void* allocate(std::size_t size);
/** Same as `allocate`, for data that never contains pointers. */
void* allocateAtomic(std::size_t size);
/** Allocates memory that is never released, but whose content is still scanned for pointers. */
void* allocatePermanent(std::size_t size);

/** Prepares the memory manager. It must be called at the start of the program. */
void initializeMemory();

/** Lets the current thread use objects while this value is alive. The main thread does not need it. */
struct ThreadRegistration {
	ThreadRegistration();
	~ThreadRegistration();
};

/**
 * The base of every garbage collected object. Instances are created with `new` and never deleted by hand.
 */
class Object {
public:
	virtual bool equals(Object* other);
	virtual int hashCode();
	virtual String toString();

	static void* operator new(std::size_t size) { return allocate(size); }
	static void* operator new(std::size_t, void* place) { return place; }
	static void operator delete(void*) {}

protected:
	~Object() = default;
};

/** The base of every interface. An interface pointer is turned into an object pointer by `toObject`. */
class Interface {
public:
	virtual void interfaceTag() {}

protected:
	~Interface() = default;
};

inline Object* toObject(Object* object) { return object; }
inline Object* toObject(std::nullptr_t) { return nullptr; }
template<class T> Object* toObject(T* object) {
	if constexpr (__is_base_of(Object, T)) return object;
	else return dynamic_cast<Object*>(object);
}

} // namespace runtime
