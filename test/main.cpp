#include <StdExt/Test/Test.h>

#include <cstdlib>
#include <iostream>

extern void testAny();
extern void testConst();
extern void testInPlace();
extern void testCollections();
extern void testCompare();
extern void testCallable();
extern void testDefaultable();
extern void testFunctionTraits();
extern void testMemory();
extern void testPredicated();
extern void testSignals();
extern void testNumber();
extern void testVec();
extern void testMatrix();
extern void testSerialize();
extern void testString();
extern void testTemplateUtility();
extern void testTypeInfo();
extern void testUtility();
extern void testStreams();
extern void testCallable();
extern void testTimer();
extern void testOperators();

int main()
{
	testCollections();
	testDefaultable();
	testOperators();
	testCompare();
	testPredicated();
	testTimer();
	testFunctionTraits();
	testCallable();
	testTemplateUtility();
	testString();
	testStreams();
	testMemory();
	testConst();
	testUtility();
	testTypeInfo();
	testVec();
	testSerialize();
	testMatrix();
	testNumber();
	testSignals();
	testInPlace();
	testAny();

	const size_t failures = StdExt::Test::failure_count;

	if ( failures > 0 )
	{
		std::cerr << failures << " test(s) failed." << std::endl;
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}
