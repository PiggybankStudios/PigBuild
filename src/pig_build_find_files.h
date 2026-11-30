/*
File:   pig_build_find_files.h
Author: Taylor Robbins
Date:   11\29\2026
Description:
	** Holds Pig_FindFiles which walks through a folder and it's subfolders and
*/

#ifndef _PIG_BUILD_FIND_FILES_H
#define _PIG_BUILD_FIND_FILES_H

#include "pig_build_base.h"
#include "pig_build_file.h"
#include "pig_build_str.h"
#include "pig_build_str_array.h.h"

typedef struct PigFindFilesArgs PigFindFilesArgs;
struct PigFindFilesArgs
{
	bool fullPaths; //Resolve each file path to an absolute path, otherwise this functions returns relative paths (to rootPath)
	u64 maxDepth; //If > 0, limit recursive walk to this depth. 1=no subfolders, 2=only direct subfolders, etc.
	const char* extension; //Shorthand for extensionsAllowList with a single element
	StrArray extensionsAllowList; //If filles, only files with one of these extensions will be added to the results
	StrArray extensionsBlockList; //Any files with one of these extensions will be skipped
	StrArray folderAllowList; //If filled, only folders that match a string in this array will be walked into
	StrArray folderBlockList; //Any folder that matches a string in this array will be skipped
	StrArray pathBlockList; //Any file that has a path that matches a string in this array will be skipped (these can be relative or absolute paths)
};
typedef struct { PigFindFilesArgs wrapped; } PigFindFilesArgs_wrapper;

#define Pig_FindFiles(rootPathNt, ...) Pig_FindFilesStr(MakeStrNt(rootPathNt), INIT(PigFindFilesArgs_wrapper){{ __VA_ARGS__ }}.wrapped)

StrArray Pig_FindFilesStr(Str rootPath, PigFindFilesArgs args)
{
	StrArray dirsToCheck = EMPTY;
	AddStrLit(&dirsToCheck, "/");
	while (dirsToCheck.length > 0)
	{
		Str nextDirRelativePath = dirsToCheck.strings[0];
		Str nextFullPath = JoinPaths(rootPath, nextDirRelativePath);
		FileIter fileIter = StartFileIter(nextFullPath);
		Str iterPath = Str_Empty_Const;
		bool iterIsFolder = false;
		while (StepFileIter(&fileIter, &iterPath, &iterIsFolder))
		{
			
		}
		RemoveStrAtIndex(&dirsToCheck, 0);
	}
}

#endif //  _PIG_BUILD_FIND_FILES_H
