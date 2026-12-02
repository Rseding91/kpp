// cppinput: a using-declaration of a std name (`using std::swap;`, which the converter removes) brings the name in to
// the end of the block it is in, where the converter writes its uses as the library's (std::swap). After that block
// the name is the program's again, and so is a function that declares it. As atomic_queue's queues swap (AtomicQueue.h,
// which Unreal Engine's task concurrency limiter uses: a member swap whose body says `using std::swap;` and swaps each
// member, then `friend void swap(AtomicQueueB& a, AtomicQueueB& b) noexcept { a.swap(b); }`, and a second queue
// class that does the same).
#include <utility>

class Queue {
public:
	Queue(int head, int tail) : head_(head), tail_(tail) {}

	void swap(Queue& b) noexcept {
		using std::swap;
		swap(head_, b.head_);
		swap(tail_, b.tail_);
	}

	friend void swap(Queue& a, Queue& b) noexcept { a.swap(b); }

	int head() const { return head_; }
	int tail() const { return tail_; }

private:
	int head_;
	int tail_;
};

class Ring {
public:
	explicit Ring(unsigned size) : size_(size) {}

	void swap(Ring& b) noexcept {
		using std::swap;
		swap(size_, b.size_);
	}

	friend void swap(Ring& a, Ring& b) noexcept { a.swap(b); }

	unsigned size() const { return size_; }

private:
	unsigned size_;
};

int main()
{
	int failures = 0;
	Queue a(1, 2), b(3, 4);
	swap(a, b);
	if (a.head() != 3 || a.tail() != 4 || b.head() != 1 || b.tail() != 2) ++failures;
	Ring r(8), s(16);
	swap(r, s);
	if (r.size() != 16 || s.size() != 8) ++failures;
	return failures;
}
