/*
   AngelCode Scripting Library
   Copyright (c) 2003-2026 Andreas Jonsson

   This software is provided 'as-is', without any express or implied
   warranty. In no event will the authors be held liable for any
   damages arising from the use of this software.

   Permission is granted to anyone to use this software for any
   purpose, including commercial applications, and to alter it and
   redistribute it freely, subject to the following restrictions:

   1. The origin of this software must not be misrepresented; you
      must not claim that you wrote the original software. If you use
      this software in a product, an acknowledgment in the product
      documentation would be appreciated but is not required.

   2. Altered source versions must be plainly marked as such, and
      must not be misrepresented as being the original software.

   3. This notice may not be removed or altered from any source
      distribution.

   The original version of this library can be located at:
   http://www.angelcode.com/angelscript/

   Andreas Jonsson
   andreas@angelcode.com
*/


//
// as_checkedmath.h
//
// The checks done on numbers with asEP_CPP_ARITHMETIC, and the messages for the ones that fail.
// Shared by the compiler, for constants, and the virtual machine
//


#ifndef AS_CHECKEDMATH_H
#define AS_CHECKEDMATH_H

#include "as_config.h"
#include "as_string.h"
#include "as_tokendef.h"
#include "as_tokenizer.h"

BEGIN_AS_NAMESPACE

// The functions return false if the result doesn't fit in the type

inline bool asCheckedAdd(asINT64 a, asINT64 b, asINT64 &result)
{
	result = asINT64(asQWORD(a) + asQWORD(b));
	return ((a ^ result) & (b ^ result)) >= 0;
}

inline bool asCheckedSub(asINT64 a, asINT64 b, asINT64 &result)
{
	result = asINT64(asQWORD(a) - asQWORD(b));
	return ((a ^ b) & (a ^ result)) >= 0;
}

inline bool asCheckedMul(asINT64 a, asINT64 b, asINT64 &result)
{
	const asINT64 lowest = asINT64(asQWORD(1) << 63);
	result = asINT64(asQWORD(a) * asQWORD(b));
	if( a == 0 || b == 0 )
		return true;
	if( (a == -1 && b == lowest) || (b == -1 && a == lowest) )
		return false;
	return result / b == a;
}

inline bool asFitsInt(asINT64 value, int &result)
{
	result = int(asDWORD(value));
	return value == asINT64(result);
}

inline bool asCheckedAdd(int a, int b, int &result) { return asFitsInt(asINT64(a) + asINT64(b), result); }
inline bool asCheckedSub(int a, int b, int &result) { return asFitsInt(asINT64(a) - asINT64(b), result); }
inline bool asCheckedMul(int a, int b, int &result) { return asFitsInt(asINT64(a) * asINT64(b), result); }

// A conversion drops the fraction, so a value up to one outside the type's range still fits
inline bool asFloatFitsInteger(double value, eTokenType type)
{
	switch( type )
	{
	case ttInt8:   return value > -129.0 && value < 128.0;
	case ttInt16:  return value > -32769.0 && value < 32768.0;
	case ttInt:    return value > -2147483649.0 && value < 2147483648.0;
	case ttInt64:  return value >= -9223372036854775808.0 && value < 9223372036854775808.0;
	case ttUInt8:  return value > -1.0 && value < 256.0;
	case ttUInt16: return value > -1.0 && value < 65536.0;
	case ttUInt:   return value > -1.0 && value < 4294967296.0;
	case ttUInt64: return value > -1.0 && value < 18446744073709551616.0;
	default:       return true;
	}
}

inline const char *asIntegerName(size_t bytes)
{
	return bytes == 8 ? "int64" : "int";
}

inline asCString asOverflowText(asINT64 a, char op, asINT64 b, size_t bytes)
{
	asCString str;
	str.Format("%lld %c %lld doesn't fit in %s", (long long)a, op, (long long)b, asIntegerName(bytes));
	return str;
}

inline asCString asNegateOverflowText(asINT64 value, size_t bytes)
{
	asCString str;
	str.Format("-(%lld) doesn't fit in %s", (long long)value, asIntegerName(bytes));
	return str;
}

inline asCString asDivideOverflowText(asINT64 value, size_t bytes)
{
	asCString str;
	str.Format("%lld divided by -1 doesn't fit in %s", (long long)value, asIntegerName(bytes));
	return str;
}

inline asCString asDivideByZeroText(int value)     { asCString str; str.Format("%d divided by zero", value); return str; }
inline asCString asDivideByZeroText(asUINT value)  { asCString str; str.Format("%u divided by zero", value); return str; }
inline asCString asDivideByZeroText(asINT64 value) { asCString str; str.Format("%lld divided by zero", (long long)value); return str; }
inline asCString asDivideByZeroText(asQWORD value) { asCString str; str.Format("%llu divided by zero", (unsigned long long)value); return str; }

inline asCString asShiftText(asINT64 count, int bits)
{
	asCString str;
	str.Format("shift by %lld, but the value has %d bits", (long long)count, bits);
	return str;
}

inline asCString asFloatRangeText(double value, eTokenType type)
{
	asCString str;
	if( value != value )
		str.Format("nan doesn't fit in %s", asCTokenizer::GetDefinition(type));
	else
		str.Format("%g doesn't fit in %s", value, asCTokenizer::GetDefinition(type));
	return str;
}

END_AS_NAMESPACE

#endif
