#include <iostream>
#include <vector>
#include <map>

#pragma once

namespace Weave
{
	class Serialisation
	{
	public:

template<typename StreamType, typename T> requires std::derived_from<StreamType, std::ostream> static void Serialise(StreamType& s, const T& t) { s << t << " "; }
template<typename StreamType, typename T> requires std::derived_from<StreamType, std::istream> static void Deserialise(StreamType& s, T& t) { s >> t; }
template<typename StreamType, typename T, typename Alloc> requires std::derived_from<StreamType, std::ostream>&& std::same_as<std::basic_string<char, std::char_traits<char>, Alloc>, T> static void Serialise(StreamType& s, const T& t) { s << t.size() << " " << t; }
template<typename StreamType, typename T, typename Alloc> requires std::derived_from<StreamType, std::istream>&& std::same_as<std::basic_string<char, std::char_traits<char>, Alloc>, T> static void Deserialise(StreamType& s, T& t) { t = ""; typename T::size_type len; s >> len; for (std::size_t i = 0; i < len; ++i) { typename T::value_type c; s >> c; t += c; } }
template<typename StreamType, typename T, typename Alloc> requires std::derived_from<StreamType, std::ostream> static void Serialise(StreamType& s, const std::vector<T, Alloc>& t) { s << t.size() << " "; for (const T& tt : t) { Serialise(s, tt);  } }
template<typename StreamType, typename T, typename Alloc> requires std::derived_from<StreamType, std::istream> static void Deserialise(StreamType& s, std::vector<T, Alloc>& t) { using VecType = std::vector<T, Alloc>; t.clear(); typename VecType::size_type len; s >> len; for (std::size_t i = 0; i < len; ++i) { typename VecType::value_type c; Deserialise(s, c); t.push_back(c); } }
template<typename StreamType, typename KeyType, typename ValueType, typename ComparisonType, typename Alloc> requires std::derived_from<StreamType, std::ostream> static void Serialise(StreamType& s, const std::map<KeyType, ValueType, ComparisonType, Alloc>& t) { s << t.size() << " "; for (auto const& [key, value] : t) { Serialise(s, key); Serialise(s, value); } }
template<typename StreamType, typename KeyType, typename ValueType, typename ComparisonType, typename Alloc> requires std::derived_from<StreamType, std::istream> static void Deserialise(StreamType& s, std::map<KeyType, ValueType, ComparisonType, Alloc>& t) { using MapType = std::map<KeyType, ValueType, ComparisonType, Alloc>; t.clear(); typename MapType::size_type len; s >> len;  for (std::size_t i = 0; i < len; ++i) { KeyType k; ValueType v; Deserialise(s, k); Deserialise(s, v); t.insert({k, v}); } }
	};
}