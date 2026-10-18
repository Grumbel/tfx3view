namespace Algorithms {


	// Binary search: From a range of possible keys (at first, this is the whole table), a central sample is picked and compared
	//	to the requested key. The comparison then decides whether the upper or the lower half of the range is re-used for the
	//	next iteration. A result is found if there remain one or zero entries in the range.
	// Consider that binary search is slower than linear search for small data sets (up to 300 integers on a Core i7 CPU). Use
	//	it only if there are many keys or if key comparisons are very slow.

	// Finds the position of the given key in the given range.
	// If the key does not exist, an iterator to the nearest lower position is returned (which makes the function suitable to
	//	to an optimal insertion position).
	// (complexity: logarithmic in length of range)
	template <
		typename Iterator,
		typename Key
	> Iterator const binaryFind(
		Iterator	toBeginning,
		Key const &	key,
		Iterator	toEnd
	) {
		assert("invalid binary search range", toBeginning <= toEnd);

		// The range's maximum is exclusive — even if there is just one element left, the minimal and maximal positions will not
		//	equal. But if they do, there are no possible entries left at all (the key does not exist). This test also rejects
		//	empty ranges — it must be performed here, not at the end of the loop.
		while(toBeginning < toEnd) {

			// The odd syntax is because it is impossible to divide pointers.
			auto const toSample = toBeginning + Number(toEnd - toBeginning) / 2u;
			assert("binary search sample out-of-range", toBeginning <= toSample);
			assert("binary search sample out-of-range", toEnd > toSample);

			// Compare the sample to the desired key. Consider that only weak ordering is required ("operator <" only).
			if(key < *toSample) {
				// Choose the lower half. The current sample can be excluded since it is lower; not lower or equal — but then
				//	again, the maximal position is exclusive!
				toEnd = toSample;
			} else if(*toSample < key) {
				// Choose the upper half. The current sample can be excluded since it is above; not above or equal.
				toBeginning = toSample + 1;
			} else {
				return toSample; // jackpot — the sample *is* the requested value
			}

			assert("invalid binary search range", toBeginning <= toEnd);
		} // while keys left

		return toBeginning; // did not find a key, but an optimal insertion position
	}


} // namespace Algorithms