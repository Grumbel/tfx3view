// A range of elements which can grow up to a statically given limit. Important for memory management without side effects.
template <
	typename	Element,
	Number		itsCapacity
> struct RangeWithCapacity
	: NonCopyAssignable
{
	static Number const capacity = itsCapacity;

	RangeWithCapacity()
		: toEnd(toBeginning)
	{
	}

	Element const & operator [](
		Size const index
	) const {
		assert("out-of-range", index < capacity);
		return toBeginning[index];
	}
	Element & operator [](
		Size const index
	) {
		assert("out-of-range", index < capacity);
		return toBeginning[index];
	}

	// (Implicitly) converts the range to a read-only range.
	operator Range<Element const>() const {
		Range<Element const> result = {
			toBeginning,
			toEnd
		};
		return result;
	}

	Element   toBeginning[itsCapacity];
	Element * toEnd;
};

// Returns an iterator to the beginning (to the first allocated element) of the given range.
template <
	typename	Element,
	Number		capacity
> Element * toBeginningOf(
	RangeWithCapacity<Element, capacity> & range
) {
	assert("invalid range with capacity", isWithin<Element const *>(range.toBeginning, range.toEnd, toEndOf(range.toBeginning)));
	return range.toBeginning;
}
template <
	typename	Element,
	Number		capacity
> Element const * toBeginningOf(
	RangeWithCapacity<Element, capacity> const & range
) {
	assert("invalid range with capacity", isWithin<Element const *>(range.toBeginning, range.toEnd, toEndOf(range.toBeginning)));
	return range.toBeginning;
}

// Returns an iterator to the end (to behind the last allocated element) of the given range.
template <
	typename	Element,
	Number		capacity
> Element * toEndOf(
	RangeWithCapacity<Element, capacity> & range
) {
	assert("invalid range with capacity", isWithin<Element const *>(range.toBeginning, range.toEnd, toEndOf(range.toBeginning)));
	return range.toEnd;
}
template <
	typename	Element,
	Number		capacity
> Element const * toEndOf(
	RangeWithCapacity<Element, capacity> const & range
) {
	assert("invalid range with capacity", isWithin<Element const *>(range.toBeginning, range.toEnd, toEndOf(range.toBeginning)));
	return range.toEnd;
}

// Returns an iterator to the end of the capacity (to behind the reserved memory) of the given range.
template <
	typename	Element,
	Number		capacity
> Element * toCapacityEndOf(
	RangeWithCapacity<Element, capacity> & range
) {
	assert("invalid range with capacity", isWithin<Element const *>(range.toBeginning, range.toEnd, toEndOf(range.toBeginning)));
	return range.toBeginning + capacity;
}
template <
	typename	Element,
	Number		capacity
> Element const * toCapacityEndOf(
	RangeWithCapacity<Element, capacity> const & range
) {
	assert("invalid range with capacity", isWithin<Element const *>(range.toBeginning, range.toEnd, toEndOf(range.toBeginning)));
	return range.toBeginning + capacity;
}

// Determines whether the given range is empty (has no elements allocated in it).
template <
	typename	Element,
	Number		capacity
> bool isEmpty(
	RangeWithCapacity<Element, capacity> const & range
) {
	assert("invalid range with capacity", isWithin<Element const *>(range.toBeginning, range.toEnd, toEndOf(range.toBeginning)));
	return range.toBeginning == range.toEnd;
}

// Determines whether the given range has at least one element allocated in it.
template <
	typename	Element,
	Number		capacity
> bool hasAny(
	RangeWithCapacity<Element, capacity> const & range
) {
	assert("invalid range with capacity", isWithin<Element const *>(range.toBeginning, range.toEnd, toEndOf(range.toBeginning)));
	return range.toBeginning < range.toEnd;
}

// Checks if the given growable range is out of capacity.
template <
	typename	Element,
	Number		capacity
> bool isFull(
	RangeWithCapacity<Element, capacity> const & range
) {
	assert("invalid range with capacity", isWithin<Element const *>(range.toBeginning, range.toEnd, toEndOf(range.toBeginning)));
	return range.toEnd == range.toBeginning + capacity;
}