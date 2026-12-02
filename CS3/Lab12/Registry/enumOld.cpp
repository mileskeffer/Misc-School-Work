// demonstrates enum type
// Mikhail Nesterenko
// 2/18/2014


#include <iostream>
#include <cstdlib>

using std::cout; using std::endl;

enum Week {Monday, Tuesday, Wednesday, Thursday, Friday, 
	  Saturday, Sunday, numWeekDays};

int main(){
   srand(time(nullptr));

   Week today=static_cast<Week>(rand() % numWeekDays);
   if(today == Saturday || today == Sunday)
      cout << "We got a weekend!\n";
   else
      cout << "We got a workday.\n";
}