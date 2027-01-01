// Fact tags: [V] verified (source named) | [M] from memory, NOT verified | [A] assumed, NOT verified
// Anything an AI wrote without [M] or [A] is a verified fact.
//
// My_Math_Lib.h, part of My_Math_Lib (version in library.properties).
// My_Math_Lib.h v1.0.1  2026-11-26
// History:
//   1.0.1  2026-11-29  Header added (UPD-111); code unchanged. Claude (Opus 5.5).
//
#pragma once
#ifndef MY_MATH_H
#define MY_MATH_H

#include <Arduino.h>
#include <stdlib.h>
#include <string>
#include <cmath>

struct MY_MATH_DEGREE_ARRAY_RETURN
{
	int holeCount = 0;
	float offSet = 0;
	float degreesApart = 0;
	float degree_Increment = 0;
	int degreeProblemIndex = 0;
	float degreeProblem = 0;
	float degrees[361];
	bool ok = true;
};

class MY_MATH
{
	public:
		MY_MATH();
		bool IsNumbers(const std::string& str);
		bool IsNumberDecimal(const std::string& str);

		MY_MATH_DEGREE_ARRAY_RETURN GET_DEGREES_FROM_NUMBER_OF_HOLES(int holeCountPassed, float offSetPassed = 0.0);
		MY_MATH_DEGREE_ARRAY_RETURN GET_DEGREES_FROM_NUMBER_OF_HOLES_str(const char* holeCountPassed, const char* offSetPassed = "0");
		
		MY_MATH_DEGREE_ARRAY_RETURN CHECK_MATH_MILLING_ARC(int holeCountPassed, float degreesApartPassed, float offSetPassed = 0.0);
		MY_MATH_DEGREE_ARRAY_RETURN CHECK_MATH_MILLING_ARC_str(const char* holeCountPassed,const char* degreesApartPassed,const char* offSetPassed = "0");

		double CONVERT_STEPS_TO_DEGREES(long count, double stepsPerRev);
		float CONVERT_STEPS_TO_NORMAL_DEGREES(int32_t steps, int32_t stepsPerRev);

		int32_t CONVERT_DEGREES_TO_STEPS(double degrees, double stepsPerRev);

		double targetDegrees = 0.0;   // ideal commanded position (unwrapped)
		long   currentSteps  = 0;     // where the motor actually is (unwrapped)

	private:
		void test();

		//


};

#endif