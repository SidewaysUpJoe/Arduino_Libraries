// Fact tags: [V] verified (source named) | [M] from memory, NOT verified | [A] assumed, NOT verified
// Anything an AI wrote without [M] or [A] is a verified fact.
//
// My_Math_Lib  1.0.1  2026-11-26
// My_Math_Lib.cpp v1.0.1  2026-11-26
// History:
//   1.0.1  2026-11-26  Hole and tooth spacing uses 360.0f / holeCount, so counts that
//          don't divide 360 keep their fraction (F-001). CHECK_MATH_MILLING_ARC_str
//          passes degreesApart and offSet in the order the function takes them
//          (F-003). Claude (Opus 5.5).
//
#include "My_Math_Lib.h"


MY_MATH::MY_MATH()
{

}

void MY_MATH::test()
{

}



double MY_MATH::CONVERT_STEPS_TO_DEGREES(long steps, double stepsPerRev)
{
	double degrees = ((steps / stepsPerRev) * 360.0F);
	return degrees ;
}

/* float MY_MATH::CONVERT_STEPS_TO_NORMAL_DEGREES(long steps, double stepsPerRev)
{

	// https://claude.ai/chat/13758b4b-6d41-4dec-89c5-5b23374cff1c
	int32_t c = fmod(-(float)steps, stepsPerRev); // (int)steps % (int)stepsPerRev;
	if (c < 0) c += stepsPerRev;                       // proper wrap for negative values
	float degrees = (float)c * 360.0f / (float)stepsPerRev;     // single rounding step only
	return degrees;
} */

float MY_MATH::CONVERT_STEPS_TO_NORMAL_DEGREES(int32_t steps, int32_t stepsPerRev) {
    int32_t c = (-steps) % stepsPerRev;
    if (c < 0) c += stepsPerRev;
    return (float)c * (360.0f / (float)stepsPerRev);
}


int32_t MY_MATH::CONVERT_DEGREES_TO_STEPS(double degrees, double stepsPerRev)
{
	//long ret = lround((degrees * stepsPerRev) / (double)360.0);  // lround
	//long ret = round(degrees * (stepsPerRev / 360.0));  // lround
	//long ret = (degrees * stepsPerRev * 2L + 360L) / (360L * 2L);

	/* float scaledDegrees = degrees * 1000L;
	long ret = ((scaledDegrees * stepsPerRev * 2L) + 360000L) / 720000L;
	ret = lroundf(ret); */

	float stepsToMove = lroundf(degrees * stepsPerRev / 360.0);
	//int32_t ret = (int32_t)llround(degrees * stepsPerRev / 360.0);
	int32_t ret = (int32_t)stepsToMove;

	return ret;
}


bool MY_MATH::IsNumbers(const std::string& str)
{
    if (str.empty()) return false;
    for (char c : str) {
         if (!isdigit(c)) {
            return false;
        }
    }
	return true;
}


bool MY_MATH::IsNumberDecimal(const std::string& str)
{
    if (str.empty()) return false;
    int decimalCount = 0;
    for (char c : str) {
        if (c == '.') {
            decimalCount++;
            // If more than one decimal point, return false
            if (decimalCount > 1) return false;
        } else if (!isdigit(c)) {
            // If character is not a digit and not a decimal point
            return false;
        }
    }
	return true;
}


MY_MATH_DEGREE_ARRAY_RETURN MY_MATH::GET_DEGREES_FROM_NUMBER_OF_HOLES_str(const char* holeCountPassed, const char* offSetPassed)
{
	int holeCount = atoi(holeCountPassed);
	float offSet = atof(offSetPassed);
	return GET_DEGREES_FROM_NUMBER_OF_HOLES(holeCount, offSet);
}

MY_MATH_DEGREE_ARRAY_RETURN MY_MATH::GET_DEGREES_FROM_NUMBER_OF_HOLES(int holeCountPassed, float offSetPassed)
{

	int holeCount = holeCountPassed;
	float offSet = offSetPassed;
	
	MY_MATH_DEGREE_ARRAY_RETURN ret = MY_MATH_DEGREE_ARRAY_RETURN();
	ret.ok = true;
	ret.holeCount = holeCount;
	ret.offSet = offSet;
	
	// ALLOCATE ARRAY WITH FIXED SIZE OF 360
	// FILL ARRAY WITH NEGITIVE VALUES FIRST SO IT CAN BE CHECKED LATER FOR REAL VALUES
	for (int x = 0; x <= 360; x++)
	{
		ret.degrees[x] = -1.0f;
	}
	
	if(holeCount == 0)
	{
		ret.ok = false;
		return ret;
	}


	float degree_Increment = 360.0f / (float)holeCount;
	
	if(degree_Increment <= 0)
	{
		ret.ok = false;
		return ret;
	}
	
	
	ret.degree_Increment = degree_Increment; // SET INCASE NEEDED LATER
	
	float degreeIncrements = offSet;

	// SET FIRST ARRAY ITEM
	ret.degrees[0] = degreeIncrements;

	// SET ARRAY ITEMS TO NUMBER OF HOLES
	for (int i = 1; i < (holeCount); i++) {
		degreeIncrements = (degreeIncrements + degree_Increment);
		ret.degrees[i] = degreeIncrements;
	}

	// CHECK TO MAKE SURE VALUE IS NOT BIGGER THEN 360, IF SO THEN THERES A PROBLEM
	//ret.ok = true;
	for (int ii = 0; ii < holeCount; ii++) {
		if(ret.degrees[ii] > 360.00)
		{
		  ret.ok = false;
		  ret.degreeProblem = ret.degrees[ii];
		  ret.degreeProblemIndex = ii;
		  break;
		}
	}

	return ret;

}





MY_MATH_DEGREE_ARRAY_RETURN MY_MATH::CHECK_MATH_MILLING_ARC_str(const char* holeCountPassed,const char* degreesApartPassed,const char* offSetPassed)
{
	int holeCount = atoi(holeCountPassed);
	float offSet = atof(offSetPassed);
	float degreesApart = atof(degreesApartPassed);
	return CHECK_MATH_MILLING_ARC(holeCount, degreesApart, offSet);
}

MY_MATH_DEGREE_ARRAY_RETURN MY_MATH::CHECK_MATH_MILLING_ARC(int holeCountPassed,float degreesApartPassed,float offSetPassed)
{

	int holeCount = holeCountPassed;
	float offSet = offSetPassed;
	float degreesApart = degreesApartPassed;

	// CHECK BOLT HOLE PATTEREN
	MY_MATH_DEGREE_ARRAY_RETURN ret = GET_DEGREES_FROM_NUMBER_OF_HOLES(holeCount, offSet);
	
	/* 
	ret.holeCount = holeCount; // SET IN ABOVE ret = GET_DEGREES_FROM_NUMBER_OF_HOLES()
	ret.offSet = offSet; // SET IN ABOVE ret = GET_DEGREES_FROM_NUMBER_OF_HOLES()
	 */
	ret.degreesApart = degreesApart;

	// CHECK FOR PROBLEM IN ABOVE ret = GET_DEGREES_FROM_NUMBER_OF_HOLES()
	if(!ret.ok)
	{
		return ret;
	}

	float totalDegreesOfAllSLots = (ret.holeCount * ret.degreesApart) + ret.offSet;
	if(totalDegreesOfAllSLots <= 0 || totalDegreesOfAllSLots > 360)
	{
		ret.ok = false;
		ret.degreeProblem = ret.degrees[holeCount-1];
		ret.degreeProblemIndex = holeCount -1;
		return ret;
	}

	// TODO: DELETE - THIS IS OLD, BUT NOT TESTED AS 04/21
	// IF THERE WAS A PROBLEM WITH INDEXING GOING BEYOND 360 IT
	// SHOULD HAVE BEEN FOUND ABOVE
	for(int ii = 1; ii < holeCount; ii++) {
		float test = ret.degrees[ii] + ret.degreesApart;
		if(test > 360.00)
		{
			ret.ok = false;
			ret.degreeProblem = ret.degrees[ii];
			ret.degreeProblemIndex = ii;
			break;
		}
	}

	return ret;
	
}