#include<stdio.h>
#include"header.h"
/* ================= Global Variables ================= */
char *external_commands[153];
extern char input_string[25];
extern char prompt[25];
extern struct stop arr[50];
extern int ind;
int pid;
int status;

void signal_handler(int sig_num)
{
	if(sig_num == SIGINT)		// sighandler for ctrl+c
	{
		if(pid == 0)			//print only in child process
		{
			printf("\n%s",prompt);//print tyhe prompt
			fflush(stdout);
			
		}
	}
	else if(sig_num == SIGTSTP)		//sighandler for ctrl+z
	{
		if(pid == 0)
		{
			printf("\n%s",prompt);
			fflush(stdout);
		}
		else
		{
			arr[ind].spid = pid;
			strcpy(arr[ind].name,input_string);
			ind++;
		}
	}
	else if(sig_num == SIGCHLD)
	{
		waitpid(-1,&status,WNOHANG);
	}
	
}

void scan_input(char *prompt,char *input_string)
{	
	signal(SIGINT,signal_handler);
	signal(SIGTSTP,signal_handler);
	extract_external_commands(external_commands);//Extract the external commands from files

	while(1)
	{
		printf("%s",prompt);
		scanf("%[^\n]",input_string);
		getchar(); 			//clearing the buffer

		if(strncmp(input_string,"PS1=",4) == 0)//to change the name of the command prompt
		{
			if(input_string[4] != ' ' || input_string[4] != '\0')//if spaces found terminate
			{
				strcpy(prompt,input_string+4);
				continue;
			}
			else
			{
				printf("The String Has Spaces\n");
				continue;
			}
		}
		char *cmd =  get_command(input_string);

		int type = check_command_type(cmd);

		if(type == BUILTIN)
		{
			execute_internal_commands(input_string);
		}	
		else if(type == EXTERNAL)
		{
			pid = fork();
			if(pid == 0)
			{
				//child process
				signal(SIGINT , SIG_DFL);
				signal(SIGTSTP , SIG_DFL);
				execute_external_commands(input_string);
				exit(0);
			}
			else
			{
				//parent process
				waitpid(pid,&status,WUNTRACED);
				pid = 0 ;
			}
		}
		else
		{
			printf("No_Commends found\n");
		}
	}
}


