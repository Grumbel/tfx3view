namespace Memory {


	struct BadAllocationException
		: Exception
	{

		// Default constructor. Prints "bad allocation request" to 'errors'.
		BadAllocationException();

	};

	// Reserves memory of the given size, in bytes. The content of the memory will be undefined.
	void * reserve(
		Size
	);

	// Reallocates the given block of memory to the given size. The memory block must have been allocated previously. Any new
	//	content will be undefined.
	void * reallocate(
		void *	previousAddress,
		Size	newSize
	);

	// Allocates the given number of POD elements. The elements will not be initialized by any means.
	template <
		typename Element
	> Range<Element> const reserveRange(
		Number const length
	) {
		assert("allocation size overflow", length == length * sizeof(Element) / sizeof(Element));

		auto const toNewElements = reinterpret_cast<Element *>(reserve(length * sizeof(Element)));
		return range(toNewElements, length);
	}

	// Releases reserved memory at the given address.
	void release(
		void const *
	);

	// Compares the given memory regions for equality.
	bool equals(
		void const *,
		void const *,
		Size
	);

	// Copies memory from the given source range to the given destination.
	// (complexity: linear in size)
	void copy(
		Byte *			toDestination,
		Byte const *	toSourcesBeginning,
		Byte const *	toSourcesEnd
	);

	// Copies the given POD object.
	template <
		typename Object
	> void copy(
		Object &		destination,
		Object const &	source
	) {
		return copy(
			reinterpret_cast<Byte *>(&destination),
			reinterpret_cast<Byte const *>(&source), reinterpret_cast<Byte const *>(&source) + sizeof(Object)
		);
	}

	// Copies trivially-copyable objects (§ 3.9) from the given source range to the given destination.
	// (complexity: linear in number of objects)
	template <
		typename Object
	> void copy(
		Object *		toDestination,
		Object const *	toSourcesBeginning,
		Object const *	toSourcesEnd
	) {
		// § 3.9:
		//	"For any object (other than a base-class sub object) of trivially copyable type T, whether or not the object holds a
		//	 valid value of type T, the underlying bytes (1.7) making up the object can be copied into an array of char or
		//	 unsigned char. If the content of the array of char or unsigned char is copied back into the object, the object
		//	 shall subsequently hold its original value."
		static_assert(TypeTraits<Object>::isTriviallyCopyable, "cannot copy memory of non-trivially-copyable object");
		return copy(
			reinterpret_cast<Byte *>(toDestination),
			reinterpret_cast<Byte const *>(toSourcesBeginning), reinterpret_cast<Byte const *>(toSourcesEnd)
		);
	}

	// Zeroes the given range of memory.
	// (complexity: linear in length of region)
	void zero(
		Byte * toRegionsBeginning,
		Byte * toRegionsEnd
	);

	// Zeroes the given POD object.
	template <
		typename Object
	> void zero(
		Object & object
	) {
		static_assert(TypeTraits<Object>::isPOD, "cannot zero memory of non-POD object");
		return zero(
			reinterpret_cast<Byte *>(&object),
			reinterpret_cast<Byte *>(&object) + sizeof object
		);
	}

	// Zeroes the given range of POD objects.
	// (complexity: linear in number of objects)
	template <
		typename Object
	> void zero(
		Range<Object> const & region
	) {
		static_assert(TypeTraits<Object>::isPOD, "cannot zero memory of non-POD objects");
		return zero(
			reinterpret_cast<Byte *>(region.toBeginning),
			reinterpret_cast<Byte *>(region.toEnd)
		);
	}


} // namespace Memory