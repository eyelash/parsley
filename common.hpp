#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>
#include <string>
#include <vector>
#include <iterator>

template <class...> using void_t = void;
template <bool B, class T = void> using enable_if_t = typename std::enable_if<B, T>::type;

template <class T> void make_vector_(std::vector<T>& v) {}
template <class T, class A0, class... A> void make_vector_(std::vector<T>& v, A0&& a0, A&&... a) {
	v.push_back(std::forward<A0>(a0));
	make_vector_(v, std::forward<A>(a)...);
}
template <class T, class... A> std::vector<T> make_vector(A&&... a) {
	std::vector<T> v;
	v.reserve(sizeof...(A));
	make_vector_(v, std::forward<A>(a)...);
	return v;
}

class Unit {
public:
	constexpr Unit() {}
	constexpr bool operator <(Unit rhs) const {
		return false;
	}
};

class Dynamic {
	int type_id;
public:
	Dynamic(int type_id): type_id(type_id) {}
	virtual ~Dynamic() {}
	int get_type_id() const {
		return type_id;
	}
};

template <class T, class U> T* as(U* u) {
	if (u && u->get_type_id() == T::TYPE_ID) {
		return static_cast<T*>(u);
	}
	else {
		return nullptr;
	}
}
template <class T, class U> const T* as(const U* u) {
	if (u && u->get_type_id() == T::TYPE_ID) {
		return static_cast<const T*>(u);
	}
	else {
		return nullptr;
	}
}

template <class T> class Reference {
	T* pointer;
public:
	Reference(T* pointer = nullptr): pointer(pointer) {}
	Reference(const Reference&) = delete;
	Reference(Reference&& reference): pointer(reference.pointer) {
		reference.pointer = nullptr;
	}
	~Reference() {
		if (pointer) {
			delete pointer;
		}
	}
	Reference& operator =(const Reference&) = delete;
	Reference& operator =(Reference&& reference) {
		if (pointer) {
			delete pointer;
		}
		pointer = reference.pointer;
		reference.pointer = nullptr;
		return *this;
	}
	operator T*() const {
		return pointer;
	}
	T* operator ->() const {
		return pointer;
	}
};

template <class T, class U> T* as(const Reference<U>& u) {
	return as<T>(static_cast<U*>(u));
}

class MoveOnly {
public:
	MoveOnly() = default;
	MoveOnly(const MoveOnly&) = delete;
	MoveOnly(MoveOnly&&) = default;
	~MoveOnly() = default;
	MoveOnly& operator =(const MoveOnly&) = delete;
	MoveOnly& operator =(MoveOnly&&) = default;
};

template <class T> class Tag {
public:
	constexpr Tag() {}
};

template <class T> class ArithmeticIterator {
	T t;
public:
	using iterator_category = std::random_access_iterator_tag;
	using value_type = T;
	using difference_type = T;
	using reference = T;
	using pointer = void;
	constexpr ArithmeticIterator(): t() {}
	constexpr ArithmeticIterator(T t): t(t) {}
	constexpr T operator *() const {
		return t;
	}
	constexpr T operator [](T i) const {
		return t + i;
	}
	ArithmeticIterator& operator ++() {
		++t;
		return *this;
	}
	ArithmeticIterator& operator --() {
		--t;
		return *this;
	}
	ArithmeticIterator operator ++(int) {
		return ArithmeticIterator(t++);
	}
	ArithmeticIterator operator --(int) {
		return ArithmeticIterator(t--);
	}
	ArithmeticIterator& operator +=(T rhs) {
		t += rhs;
		return *this;
	}
	ArithmeticIterator& operator -=(T rhs) {
		t -= rhs;
		return *this;
	}
	friend constexpr ArithmeticIterator operator +(ArithmeticIterator lhs, T rhs) {
		return ArithmeticIterator(lhs.t + rhs);
	}
	friend constexpr ArithmeticIterator operator +(T lhs, ArithmeticIterator rhs) {
		return ArithmeticIterator(lhs + rhs.t);
	}
	friend constexpr ArithmeticIterator operator -(ArithmeticIterator lhs, T rhs) {
		return ArithmeticIterator(lhs.t - rhs);
	}
	friend constexpr T operator -(ArithmeticIterator lhs, ArithmeticIterator rhs) {
		return lhs.t - rhs.t;
	}
	friend constexpr bool operator ==(ArithmeticIterator lhs, ArithmeticIterator rhs) {
		return lhs.t == rhs.t;
	}
	friend constexpr bool operator !=(ArithmeticIterator lhs, ArithmeticIterator rhs) {
		return lhs.t != rhs.t;
	}
	friend constexpr bool operator <(ArithmeticIterator lhs, ArithmeticIterator rhs) {
		return lhs.t < rhs.t;
	}
	friend constexpr bool operator <=(ArithmeticIterator lhs, ArithmeticIterator rhs) {
		return lhs.t <= rhs.t;
	}
	friend constexpr bool operator >(ArithmeticIterator lhs, ArithmeticIterator rhs) {
		return lhs.t > rhs.t;
	}
	friend constexpr bool operator >=(ArithmeticIterator lhs, ArithmeticIterator rhs) {
		return lhs.t >= rhs.t;
	}
};

template <class I> class Range {
	I begin_;
	I end_;
public:
	constexpr Range(I begin_, I end_): begin_(begin_), end_(end_) {}
	I begin() const {
		return begin_;
	}
	I end() const {
		return end_;
	}
	std::size_t size() const {
		return end_ - begin_;
	}
	bool empty() const {
		return !(begin_ != end_);
	}
	Range subrange(std::size_t pos, std::size_t count) const {
		return Range(begin_ + pos, begin_ + pos + count);
	}
	Range subrange(std::size_t pos) const {
		return Range(begin_ + pos, end_);
	}
	Range<std::reverse_iterator<I>> reverse() const {
		return Range<std::reverse_iterator<I>>(std::reverse_iterator<I>(end_), std::reverse_iterator<I>(begin_));
	}
};
template <class T> constexpr enable_if_t<std::is_arithmetic<T>::value, Range<ArithmeticIterator<T>>> range(T begin_, T end_) {
	return Range<ArithmeticIterator<T>>(ArithmeticIterator<T>(begin_), ArithmeticIterator<T>(end_));
}
template <class T> constexpr enable_if_t<std::is_arithmetic<T>::value, Range<ArithmeticIterator<T>>> range(T end_) {
	return Range<ArithmeticIterator<T>>(ArithmeticIterator<T>(), ArithmeticIterator<T>(end_));
}
template <class I> enable_if_t<!std::is_arithmetic<I>::value, Range<I>> range(I begin_, I end_) {
	return Range<I>(begin_, end_);
}
template <class T, std::size_t N> Range<T*> range(T (&array)[N]) {
	return Range<T*>(array, array + N);
}
template <class T> Range<const T*> range(const std::vector<T>& v) {
	return Range<const T*>(v.data(), v.data() + v.size());
}

class StringView {
	const char* string;
	std::size_t length;
	static constexpr int strcmp(const char* s0, const char* s1) {
		return *s0 != *s1 ? static_cast<unsigned char>(*s0) - static_cast<unsigned char>(*s1) : *s0 == '\0' ? 0 : strcmp(s0 + 1, s1 + 1);
	}
	static constexpr int memcmp(const char* s0, const char* s1, std::size_t n) {
		return n == 0 ? 0 : *s0 != *s1 ? static_cast<unsigned char>(*s0) - static_cast<unsigned char>(*s1) : memcmp(s0 + 1, s1 + 1, n - 1);
	}
	static constexpr const char* strchr(const char* s, char c) {
		return *s == c ? s : *s == '\0' ? nullptr : strchr(s + 1, c);
	}
	static constexpr const char* memchr(const char* s, char c, std::size_t n) {
		return n == 0 ? nullptr : *s == c ? s : memchr(s + 1, c, n - 1);
	}
	static constexpr std::size_t strlen(const char* s) {
		return strchr(s, '\0') - s;
	}
public:
	constexpr StringView(): string(nullptr), length(0) {}
	constexpr StringView(const char* string, std::size_t length): string(string), length(length) {}
	constexpr StringView(const char* s): StringView(s, strlen(s)) {}
	StringView(const std::string& s): StringView(s.data(), s.size()) {}
	constexpr char operator [](std::size_t i) const {
		return string[i];
	}
	constexpr char operator *() const {
		return *string;
	}
	explicit constexpr operator bool() const {
		return string != nullptr;
	}
	constexpr std::size_t size() const {
		return length;
	}
	constexpr const char* data() const {
		return string;
	}
	constexpr bool empty() const {
		return length == 0;
	}
	constexpr bool operator ==(const StringView& s) const {
		return length != s.length ? false : memcmp(string, s.string, length) == 0;
	}
	constexpr bool operator !=(const StringView& s) const {
		return !operator ==(s);
	}
	constexpr bool operator <(const StringView& s) const {
		// note that this is not a lexicographical ordering, shorter strings will be ordered before longer strings
		return length != s.length ? length < s.length : memcmp(string, s.string, length) < 0;
	}
	constexpr const char* begin() const {
		return string;
	}
	constexpr const char* end() const {
		return string + length;
	}
	constexpr bool contains(char c) const {
		return memchr(string, c, length);
	}
	constexpr StringView substr(std::size_t pos, std::size_t count) const {
		return StringView(string + pos, count);
	}
	constexpr StringView substr(std::size_t pos) const {
		return StringView(string + pos, length - pos);
	}
	constexpr bool starts_with(const StringView& s) const {
		return length < s.length ? false : memcmp(string, s.string, s.length) == 0;
	}
	constexpr bool ends_with(const StringView& s) const {
		return length < s.length ? false : memcmp(string + length - s.length, s.string, s.length) == 0;
	}
	std::string to_string() const {
		return std::string(string, length);
	}
};

inline std::uint32_t next_code_point(StringView& s) {
	std::uint32_t code_point = 0;
	if (s.size() >= 1 && (s[0] & 0b1000'0000) == 0b0000'0000) {
		code_point = s[0];
		s = s.substr(1);
	}
	else if (s.size() >= 2 && (s[0] & 0b1110'0000) == 0b1100'0000) {
		code_point |= (s[0] & 0b0001'1111) << 6;
		code_point |= (s[1] & 0b0011'1111);
		s = s.substr(2);
	}
	else if (s.size() >= 3 && (s[0] & 0b1111'0000) == 0b1110'0000) {
		code_point |= (s[0] & 0b0000'1111) << 12;
		code_point |= (s[1] & 0b0011'1111) << 6;
		code_point |= (s[2] & 0b0011'1111);
		s = s.substr(3);
	}
	else if (s.size() >= 4 && (s[0] & 0b1111'1000) == 0b1111'0000) {
		code_point |= (s[0] & 0b0000'0111) << 18;
		code_point |= (s[1] & 0b0011'1111) << 12;
		code_point |= (s[2] & 0b0011'1111) << 6;
		code_point |= (s[3] & 0b0011'1111);
		s = s.substr(4);
	}
	return code_point;
}

inline std::string from_code_point(std::uint32_t code_point) {
	std::string s;
	if (code_point < 0b1000'0000) {
		s.push_back(code_point);
	}
	else if (code_point < 0b1000'0000'0000) {
		s.push_back(0b1100'0000 | code_point >> 6);
		s.push_back(0b1000'0000 | code_point & 0b0011'1111);
	}
	else if (code_point < 0b0001'0000'0000'0000'0000) {
		s.push_back(0b1110'0000 | code_point >> 12);
		s.push_back(0b1000'0000 | code_point >> 6 & 0b0011'1111);
		s.push_back(0b1000'0000 | code_point & 0b0011'1111);
	}
	else if (code_point < 0b0010'0000'0000'0000'0000'0000) {
		s.push_back(0b1111'0000 | code_point >> 18);
		s.push_back(0b1000'0000 | code_point >> 12 & 0b0011'1111);
		s.push_back(0b1000'0000 | code_point >> 6 & 0b0011'1111);
		s.push_back(0b1000'0000 | code_point & 0b0011'1111);
	}
	return s;
}

class CodePoints {
	StringView s;
public:
	class Iterator {
		StringView s;
		std::uint32_t code_point;
	public:
		Iterator(const StringView& s): s(s), code_point(next_code_point(this->s)) {}
		Iterator(): s(), code_point(0) {}
		bool operator !=(const Iterator& rhs) const {
			return code_point != rhs.code_point;
		}
		std::uint32_t operator *() const {
			return code_point;
		}
		Iterator& operator ++() {
			code_point = next_code_point(s);
			return *this;
		}
	};
	constexpr CodePoints(const StringView& s): s(s) {}
	Iterator begin() const {
		return Iterator(s);
	}
	Iterator end() const {
		return Iterator();
	}
};
constexpr CodePoints code_points(const StringView& s) {
	return CodePoints(s);
}

class Index {
	std::size_t index;
public:
	constexpr Index(): index(-1) {}
	constexpr Index(std::size_t index): index(index) {}
	explicit constexpr operator bool() const {
		return index != Index().index;
	}
	constexpr std::size_t operator *() const {
		return index;
	}
};

class SourceLocation {
public:
	std::size_t begin;
	std::size_t end;
	constexpr SourceLocation(): begin(-1), end(-1) {}
	constexpr SourceLocation(std::size_t location): begin(location), end(location + 1) {}
	constexpr SourceLocation(std::size_t begin, std::size_t end): begin(begin), end(end) {}
	explicit constexpr operator bool() const {
		return begin != SourceLocation().begin && end != SourceLocation().end;
	}
	constexpr SourceLocation operator -(const SourceLocation& rhs) const {
		return SourceLocation(begin, rhs.end);
	}
};
