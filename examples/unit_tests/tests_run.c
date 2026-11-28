/*
File:   tests_run.c
Author: Taylor Robbins
Date:   11\13\2026
Description: 
	** Holds tests for Scan code inside "pig_build_run.h"
*/

#if BUILDING_ON_WINDOWS
void CommandPromptEchoTest(bool useStdErr, Str stringToEcho, Str expectedEcho)
{
	if (IsEmptyStr(expectedEcho)) { expectedEcho = JoinStrings2(stringToEcho, StrLit("\r\n")); }
	
	CliArgs args = EMPTY;
	AddArgStr(&args, CLI_UNQUOTED_ARG, stringToEcho);
	
	Str echoOutput = Str_Empty_Const;
	Pig_Run(useStdErr ? "1>&2 echo" : "echo",
		.args=args,
		.runInShell=true,
		.stdoutPntr=useStdErr ? nullptr : &echoOutput,
		.stderrPntr=useStdErr ? &echoOutput : nullptr
	);
	
	Str expectedEchoHex = ConvertNonAsciiGlyphCharsToHex(expectedEcho, true, false, "<%02X>");
	Str echoOutputHex = ConvertNonAsciiGlyphCharsToHex(echoOutput, true, false, "<%02X>");
	AssertFmt(StrExactEquals(echoOutput, expectedEcho), "Expected output to be\n%.*s\nnot\n%.*s", StrPrint(expectedEchoHex), StrPrint(echoOutputHex))
	// PrintLine("Echo gave us%s: %.*s", useStdErr ? " (Through stderr)" : "", StrPrint(echoOutputHex));
	
	FreeStr(&echoOutputHex);
	FreeStr(&echoOutput);
}
#endif //BUILDING_ON_WINDOWS

void RunTests_Run()
{
	#if BUILDING_ON_WINDOWS
	
	Str dirOutput = Str_Empty_Const;
	Pig_Run("dir", .runInShell=true, .stdoutPntr=&dirOutput);
	PrintLine("dir printed %llu bytes", dirOutput.length);
	
	CommandPromptEchoTest(false, StrLit("Hello World!"), Str_Empty);
	CommandPromptEchoTest(true,  StrLit("Hello Error!"), Str_Empty);
	CommandPromptEchoTest(false, StrLit("a\bc"), Str_Empty);
	CommandPromptEchoTest(false, StrLit("a \t c"), Str_Empty);
	CommandPromptEchoTest(false, StrLit("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"), Str_Empty);
	CommandPromptEchoTest(false, StrLit("~!@#$?.,-=_+:;[]{}()`\' \" \\%*"), Str_Empty); //NOTE: Characters that cause problems: ^ < > / | &
	
	//TODO: Can we get this working on MacOS (zsh)?
	Assert(Pig_Run("exit 0",   .runInShell=true) == 0);
	Assert(Pig_Run("exit 1",   .runInShell=true, .ignoreFailure=true) == 1);
	Assert(Pig_Run("exit 42",  .runInShell=true, .ignoreFailure=true) == 42);
	Assert(Pig_Run("exit 255", .runInShell=true, .ignoreFailure=true) == 255);
	Assert(Pig_Run("exit 256", .runInShell=true, .ignoreFailure=true) == 256); //NOTE: Unix truncates to 8-bit exit status?
	
	#elif BUILDING_ON_UNIX
	
	Str echoOutput = Str_Empty_Const;
	Pig_Run("echo Hello World", .runInShell=true, .stdoutPntr=&echoOutput);
	PrintLine("echo printed %llu bytes:\n%s", echoOutput.length, ConvertNonAsciiGlyphCharsToHex(echoOutput, true, false, "<%02X>").chars);
	Assert(StrExactEquals(echoOutput, StrLit("Hello World\n")));
	
	Str lsOutput = Str_Empty_Const;
	Pig_Run("ls", .runInShell=true, .stdoutPntr=&lsOutput);
	PrintLine("ls printed %llu bytes:\n%s", lsOutput.length, ConvertNonAsciiGlyphCharsToHex(lsOutput, true, false, "<%02X>").chars);
	
	Pig_Run("ls -l", .runInShell=true, .stdoutPntr=&lsOutput);
	PrintLine("ls -l printed %llu bytes:\n%s", lsOutput.length, ConvertNonAsciiGlyphCharsToHex(lsOutput, true, false, "<%02X>").chars);
	
	CliArgs args1 = EMPTY; AddArg(&args1, "-l"); AddArg(&args1, "-a");
	Pig_Run("ls", .runInShell=true, .args=args1);
	
	#endif
	
	CliArgs args2 = EMPTY; AddTaggedArg(&args2, "clang", "-c"); AddTaggedArg(&args2, "cl", "/c");
	#if BUILDING_ON_UNIX
	Pig_Run("clang", .args=args2, .exeTags=MakeStrArrayVa("clang"), .dryRun=true);
	#elif BUILDING_ON_WINDOWS
	Pig_Run("cl", .args=args2, .exeTags=MakeStrArrayVa("cl"), .dryRun=true);
	#endif
	
	#if BUILDING_ON_UNIX
	Pig_Run("clang abcdf",
		.errorMsg="Clang returned an error but we didn't exit because we set ignoreFailure",
		.ignoreFailure=true
	);
	
	PigRunIgnoreFailures = true;
	Pig_Run("clang abcdf", .errorMsg="Clang returned an error but we aren't exiting because PigRunIgnoreFailures global is enabled!");
	PigRunIgnoreFailures = false;
	
	Pig_Run("clang abcdf", .errorMsg="Goodbye :)");
	AssertMsg(false, "Unreachable!");
	#endif //BUILDING_ON_UNIX
}
