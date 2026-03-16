#include "header.h"
char prompt[25] = "Minishell$: ";
char input_string[25];				//input which we will give
int main()
{
	system("clear");
	scan_input(prompt,input_string);
}
