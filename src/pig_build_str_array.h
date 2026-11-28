/*
File:   pig_build_str_array.h
Author: Taylor Robbins
Date:   06\20\2025
Description:
	** StrArray (aka Array_Str) is TYPED_ARRAY (see pig_build_array.h) of Str (see pig_build_str.h)
	** with some extra logic on top to copy the strings when they are added and free
	** them when they are removed. Also function names like AddStr are slightly shorter
	** than they would be directly generated from TYPED_ARRAY
*/

#ifndef _PIG_BUILD_STR_ARRAY_H
#define _PIG_BUILD_STR_ARRAY_H

#include "pig_build_base.h"
#include "pig_build_array.h"
#include "pig_build_str.h"

// The true name of the struct is Array_Str but
// In order for our wrapper functions below to not conflict with the generated API
// function names, we make the real name of the array Array_Str and make an alias "StrArray"
TYPED_ARRAY(Array_Str, Str, strings);
typedef Array_Str StrArray;

#if LANGUAGE_IS_C
#define MakeStrArray_Const(lengthValue, allocLengthValue, stringsValue) { .length=(lengthValue), .allocLength=(allocLengthValue), .strings=(stringsValue) }
#else
#define MakeStrArray_Const(lengthValue, allocLengthValue, stringsValue) { (lengthValue), (allocLengthValue), (stringsValue) }
#endif
#define MakeStrArray(length, allocLength, strings) INIT(StrArray)MakeStrArray_Const((length), (allocLength), (strings))
#define StrArray_Empty_Const MakeStrArray_Const(0, 0, nullptr)
#define StrArray_Empty       MakeStrArray(0, 0, nullptr)

void FreeStrArray(StrArray* array)
{
	for (u64 sIndex = 0; sIndex < array->length; sIndex++) { FreeStr(&array->strings[sIndex]); }
	FreeArray_Str(array);
}
void EmptyStrArray(StrArray* array)
{
	for (u64 sIndex = 0; sIndex < array->length; sIndex++) { FreeStr(&array->strings[sIndex]); }
	EmptyArray_Str(array);
}

Str* AddStr(StrArray* array, Str newString)
{
	Str* result = AddValueArray_Str(array, CopyStr(newString));
	return result;
}
#define AddStrLit(arrayPntr, strLit)     AddStr((arrayPntr), StrLit(strLit))
#define AddStrNt(arrayPntr, nullTermStr) AddStr((arrayPntr), MakeStrNt(nullTermStr))

Str* InsertStr(StrArray* array, Str newString, u64 insertIndex)
{
	Str* result = InsertItemArray_Str(array, insertIndex);
	*result = CopyStr(newString);
	return result;
}

Str* AddStrArray(StrArray* dest, const StrArray* src)
{
	Str* result = AppendArray_Str(dest, src);
	for (u64 sIndex = 0; sIndex < src->length; sIndex++)
	{
		result[sIndex] = CopyStr(src->strings[sIndex]);
	}
	return result;
}

void RemoveStrAtIndex(StrArray* array, u64 index)
{
	Assert(index < array->length);
	FreeStr(&array->strings[index]);
	RemoveItemArray_Str(array, index);
}

void PopStr(StrArray* array)
{
	Assert(array->length >= 1);
	FreeStr(&array->strings[array->length-1]);
	PopItemArray_Str(array);
}

u64 FindStr(const StrArray* array, Str targetStr, bool ignoreCase)
{
	for (u64 sIndex = 0; sIndex < array->length; sIndex++)
	{
		if (StrEquals(array->strings[sIndex], targetStr, ignoreCase))
		{
			return sIndex;
		}
	}
	return array->length;
}
bool ContainsStr(const StrArray* array, Str targetStr, bool ignoreCase)
{
	return (FindStr(array, targetStr, ignoreCase) < array->length);
}

bool RemoveStr(StrArray* array, Str targetStr, bool ignoreCase)
{
	u64 index = FindStr(array, targetStr, ignoreCase);
	if (index >= array->length) { return false; }
	else
	{
		RemoveStrAtIndex(array, index);
		return true;
	}
}

Str JoinStrArray(const StrArray* array, Str joinerStr, bool joinersAroundEmptyParts)
{
	Str result = Str_Empty_Const;
	for (u64 sIndex = 0; sIndex < array->length; sIndex++)
	{
		if (array->strings[sIndex].length > 0 || joinersAroundEmptyParts)
		{
			if (result.length > 0) { result.length += joinerStr.length; }
			result.length += array->strings[sIndex].length;
		}
	}
	result = AllocStr(result.length);
	u64 byteIndex = 0;
	for (u64 sIndex = 0; sIndex < array->length; sIndex++)
	{
		if (array->strings[sIndex].length > 0 || joinersAroundEmptyParts)
		{
			if (byteIndex > 0)
			{
				if (joinerStr.length > 0) { memcpy(&result.bytes[byteIndex], joinerStr.bytes, joinerStr.length); }
				byteIndex += joinerStr.length;
			}
			if (array->strings[sIndex].length > 0) { memcpy(&result.bytes[byteIndex], array->strings[sIndex].bytes, array->strings[sIndex].length); }
			byteIndex += array->strings[sIndex].length;
		}
	}
	return result;
}

StrArray SplitStringBySpacesOutsideQuotes(Str fullString)
{
	StrArray resultArray = EMPTY;
	bool insideQuotes = false;
	u64 prevSplitIndex = 0;
	bool prevCharWasEscape = false;
	for (u64 cIndex = 0; cIndex <= fullString.length; cIndex++)
	{
		char nextChar = (cIndex < fullString.length) ? fullString.chars[cIndex] : '\0';
		if (!insideQuotes && (nextChar == ' ' || nextChar == '\0'))
		{
			Str resultStr = StrSlice(fullString, prevSplitIndex, cIndex);
			if (resultStr.length > 0) { AddStr(&resultArray, resultStr); }
			prevSplitIndex = cIndex+1;
		}
		else if (nextChar == '\"' && (!prevCharWasEscape || !insideQuotes))
		{
			insideQuotes = !insideQuotes;
		}
		prevCharWasEscape = (insideQuotes && nextChar == '\\' && !prevCharWasEscape);
	}
	return resultArray;
}

u64 SplitStrIntoArray(StrArray* arrayOut, bool includeEmptyParts, Str separatorStr, Str joinedStr)
{
	u64 numParts = 0;
	u64 prevSepIndex = 0;
	for (u64 cIndex = 0; cIndex <= joinedStr.length; cIndex++)
	{
		if ((cIndex + separatorStr.length <= joinedStr.length && memcmp(&joinedStr.chars[cIndex], separatorStr.chars, separatorStr.length) == 0) ||
			cIndex == joinedStr.length)
		{
			Str partStr = StrSlice(joinedStr, prevSepIndex, cIndex);
			if (!IsEmptyStr(partStr) || includeEmptyParts)
			{
				if (arrayOut != nullptr) { AddStr(arrayOut, partStr); }
				numParts++;
			}
			prevSepIndex = cIndex + separatorStr.length;
		}
	}
	return numParts;
}
#define SplitStrIntoArrayNt(arrayOutPntr, includeEmptyParts, separatorNullTerm, joinedNullTerm) SplitStrIntoArray((arrayOutPntr), (includeEmptyParts), MakeStrNt(separatorNullTerm), MakeStrNt(joinedNullTerm))
#define SplitStrIntoArrayLit(arrayOutPntr, includeEmptyParts, separatorStrLit, joinedStrLit)    SplitStrIntoArray((arrayOutPntr), (includeEmptyParts), StrLit(separatorStrLit), StrLit(joinedStrLit))

StrArray MakeStrArrayBySplitting(bool includeEmptyParts, Str separatorStr, Str joinedStr)
{
	StrArray result = EMPTY;
	SplitStrIntoArray(&result, includeEmptyParts, separatorStr, joinedStr);
	return result;
}
#define MakeStrArrayBySplittingNt(includeEmptyParts, separatorNullTerm, joinedNullTerm) MakeStrArrayBySplitting((includeEmptyParts), MakeStrNt(separatorNullTerm), MakeStrNt(joinedNullTerm))
#define MakeStrArrayBySplittingLit(includeEmptyParts, separatorStrLit, joinedStrLit)    MakeStrArrayBySplitting((includeEmptyParts), StrLit(separatorStrLit), StrLit(joinedStrLit))

// NOTE: The following functions are a bit experimental and may be slightly confusing with their macro
//       wrappers but they allow you to make StrArrays or add to them in ergonamic ways.
//
//       For example:
//         StrArray sourceFiles = MakeStrArrayVa("main.c", "file.c", "ui.c");
//         AddStrsVa(&sourceFiles, "helpers.c", "debug.c");
//
// NOTE: In order for this to work we need a first argument AND we need a nullptr as the last argument.
//       The first argument is required for the va_start call (if compiling in C23+ you could omit this).
//       The nullptr last argument is required so we can discover the number of arguments automatically.
//       Both requirements are enforced by the macros, so you should call those, not the functions with trailing underscore.
//
// NOTE: You cannot have a trailing comma at the end of your strings, and you cannot have nullptr as a value (use "" instead)

StrArray MakeStrArrayVa_(int firstArgument, ...)
{
	StrArray result = EMPTY;
	va_list args;
	va_start(args, firstArgument); //omitting second argument here is available after C23
	while (true)
	{
		const char* nextStr = va_arg(args, const char*);
		if (nextStr == nullptr) { break; }
		AddStrNt(&result, nextStr);
	}
	va_end(args);
	return result;
}
#define MakeStrArrayVa(...) MakeStrArrayVa_(0, ##__VA_ARGS__, (const char*)0)

void AddStrsVa_(StrArray* array, ...)
{
	va_list args;
	va_start(args, array);
	while (true)
	{
		const char* nextStr = va_arg(args, const char*);
		if (nextStr == nullptr) { break; }
		AddStrNt(array, nextStr);
	}
	va_end(args);
}
#define AddStrsVa(arrayPntr, ...) AddStrsVa_((arrayPntr), ##__VA_ARGS__, (const char*)0)

#define STR_VA_ARGS_SENTINEL MakeStr(UINT64_MAX, nullptr)
StrArray MakeStrArrayVaStr_(int firstArgument, ...)
{
	StrArray result = EMPTY;
	va_list args;
	va_start(args, firstArgument); //omitting second argument here is available after C23
	while (true)
	{
		Str nextStr = va_arg(args, Str);
		if (nextStr.length == UINT64_MAX) { break; }
		AddStr(&result, nextStr);
	}
	va_end(args);
	return result;
}
#define MakeStrArrayVaStr(...) MakeStrArrayVaStr_(0, ##__VA_ARGS__, STR_VA_ARGS_SENTINEL)

void AddStrsVaStr_(StrArray* array, ...)
{
	va_list args;
	va_start(args, array);
	while (true)
	{
		Str nextStr = va_arg(args, Str);
		if (nextStr.length == UINT64_MAX) { break; }
		AddStr(array, nextStr);
	}
	va_end(args);
}
#define AddStrsVaStr(arrayPntr, ...) AddStrsVaStr_((arrayPntr), ##__VA_ARGS__, STR_VA_ARGS_SENTINEL)

#endif //  _PIG_BUILD_STR_ARRAY_H
