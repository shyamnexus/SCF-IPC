#pragma once

#include <hl/config.h>
#include <boost/algorithm/hex.hpp>
#include <boost/range/value_type.hpp>
#include <boost/range/size.hpp>
#include <boost/range/iterator_range.hpp>
#include <string>

namespace hl
{
	namespace crypto
	{
		namespace hex
		{
#define HL_CRYPTO_HEX_ENCODE_OUT_SIZE(input_size) ((input_size) << 1)

			template <typename Range>
			inline size_t encode_out_size(const Range& r)
			{
				return HL_CRYPTO_HEX_ENCODE_OUT_SIZE(
					boost::size(r) * sizeof(typename boost::range_value<Range>::type)
				);
			}

			template <typename Range, typename OutIt>
			inline void encode(const Range& r, OutIt out, bool to_lower = false)
			{
				if (to_lower)
					boost::algorithm::hex_lower(boost::begin(r), boost::end(r), out);
				else
					boost::algorithm::hex(boost::begin(r), boost::end(r), out);
			}

			template <typename Range>
			inline std::string encode(const Range& r, bool to_lower = false)
			{
				std::string ret;
				ret.reserve(encode_out_size(r));
				encode(r, std::back_inserter(ret), to_lower);
				return ret;
			}

#define HL_CRYPTO_HEX_DECODE_OUT_SIZE(input_size, out_elem_size) (((input_size) >> 1) / (out_elem_size))

			template <typename ValueType, typename Range>
			inline size_t decode_out_size(const Range& r)
			{
				return HL_CRYPTO_HEX_DECODE_OUT_SIZE(
					boost::size(r),
					sizeof(ValueType)
				);
			}

			template <typename Range, typename OutIt>
			HL_ATTRIBUTE_NODISCARD inline bool decode(const Range& r, OutIt out)
			{
				try
				{
					(void)boost::algorithm::unhex(
						boost::begin(r),
						boost::end(r),
						out
					);
					return true;
				}
				catch (...)
				{
					return false;
				}
			}
		}	
	}
}