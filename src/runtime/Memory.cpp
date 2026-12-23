#include "runtime/Runtime.h"

#define GC_THREADS
#include <gc.h>

namespace runtime {

static void* checkAllocated(void* memory) {
	if (!memory) throw std::bad_alloc();
	return memory;
}

void* allocate(std::size_t size) { return checkAllocated(GC_MALLOC(size)); }
void* allocateAtomic(std::size_t size) { return checkAllocated(GC_MALLOC_ATOMIC(size)); }
void* allocatePermanent(std::size_t size) { return checkAllocated(GC_MALLOC_UNCOLLECTABLE(size)); }

void initializeMemory() {
	GC_set_all_interior_pointers(1);
	GC_INIT();
	GC_allow_register_threads();
	// Android loads the library, which already creates objects, in another thread than the game.
	if (!GC_thread_is_registered()) {
		GC_stack_base stack;
		GC_get_stack_base(&stack);
		GC_register_my_thread(&stack);
	}
}

ThreadRegistration::ThreadRegistration() {
	GC_stack_base base;
	GC_get_stack_base(&base);
	GC_register_my_thread(&base);
}
ThreadRegistration::~ThreadRegistration() { GC_unregister_my_thread(); }

bool Object::equals(Object* other) { return this == other; }
int Object::hashCode() { return static_cast<int>(reinterpret_cast<intptr_t>(this) >> 4); }
String Object::toString() { return Class::of(this)->getName(); }

int compareObjects(Object* a, Object* b) {
	auto compare = [&]<class T>(T*) {
		return isBoxed<T>(a) && isBoxed<T>(b);
	};
	if (compare(static_cast<String*>(nullptr))) return unbox<String>(a).compareTo(unbox<String>(b));
	if (compare(static_cast<Integer*>(nullptr))) return unbox<Integer>(a).compareTo(unbox<Integer>(b));
	if (compare(static_cast<Float*>(nullptr))) return unbox<Float>(a).compareTo(unbox<Float>(b));
	if (compare(static_cast<Double*>(nullptr))) return unbox<Double>(a).compareTo(unbox<Double>(b));
	auto* first = dynamic_cast<Enum*>(a);
	auto* second = dynamic_cast<Enum*>(b);
	if (first && second) return first->ordinal() - second->ordinal();
	throwClassCast(a, "Comparable");
}

} // namespace runtime
