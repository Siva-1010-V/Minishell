#include "header.h"

char *builtins[] = {"echo", "printf", "read", "cd", "pwd", "pushd", "popd", "dirs", "let", "eval",
						"set", "unset", "export", "declare", "typeset", "readonly", "getopts", "source",
						"exit", "exec", "shopt", "caller", "true", "type", "hash", "bind", "help","jobs","bg","fg", NULL};

extern char* external_commands[154];
char command[20];
struct stop arr[50];	
extern int status;
int ind = 0;


char *get_command(char *input_string)
{
	int i=0;
	while(input_string[i] != ' ' && input_string[i] != '\0')//if space and NULL character is found break the loop 
	{
		command[i] = input_string[i];						//until NULL store the input_command
		i++;
	}
	command[i] = '\0';										//making the last character as NULL
	return command;
}

/* =========== Check Given Command is External or Internal ===========*/
int check_command_type(char *command)
{
	for(int i=0 ; builtins[i] ; i++)
	{
		if(strcmp(builtins[i],command) == 0)	//if internal commands found
		{
			return BUILTIN;
		}
	}
	
	for(int i=0 ;external_commands[i] ; i++)
	{
		if((strncmp(external_commands[i],command,strlen(command)) == 0))//if external commands found
		{
			
			return EXTERNAL;
		}
	}
	return NO_COMMAND;
}

void extract_external_commands(char **external_commands)
{
	int  fp = open("ext_commands.txt",O_RDONLY);//Open the file in Read mode

	if(fp == -1)								//if file not opened
	{
		perror("File opened Failed\n");			//return failure
		exit(0);
	}

	int i=0 ;
	int index = 0;
	char arr[100];
	char ch;

	while(read(fp,&ch,1) > 0)				//read the external commands charcter by character
	{
		if(ch == '\n')						//if new line found
		{
			arr[i] = '\0';					//make array as NULL
			external_commands[index] = malloc(strlen(arr) + 1);//Create memory Dynamically
			strcpy(external_commands[index],arr);//Copy it to external array
			index++;							//move to the next index
			i=0;
		}
		else
		{
			arr[i++] = ch;					
		}
	}
	external_commands[index] = NULL;    //Make the last index as NULL
	close(fp);							//close the file
}

extern int status;
/* Function to execute Internal Commands */
void execute_internal_commands(char *input_string)
{
	//exit,pwd,cd
   	if((strcmp(input_string,"exit") == 0) && (input_string[4] == '\0' || input_string[4] == ' '))//To exit the current program
	{
		exit(0);
	}
	else if((strncmp(input_string,"pwd",3) == 0))//To get the cuurent process Path
	{
		char buff[100];
		getcwd(buff,100);
		printf("%s\n",buff);
	}
	else if((strncmp(input_string,"cd",2) == 0))//To change the directory
	{
		char *token = strtok(input_string," ");
		token = strtok(NULL," ");
		chdir(token);
		chdir(input_string+3);
		//getcwd();
	}
	else if(strcmp(input_string,"echo $$") == 0)//To print current process pid
	{
		printf("%d\n",getpid());
	}
	else if(strcmp(input_string,"echo $?") == 0)//To check the previous execution is normal or abnormal 
	{
		if(WIFEXITED(status))//it will return the Exit status
		{
			printf("%d\n",WEXITSTATUS(status));
		}
		else
		{
			printf("%d\n",555);
		}
	}
	else if(strcmp(input_string,"echo $SHELL") == 0)//path of the shell
	{
		printf("%s\n",getenv("SHELL"));
	}

	else if(strcmp(input_string,"jobs") == 0)// Print stopped jobs (eg : sleep 10)
	{
		for(int i=0 ; i < ind ;i++)
		{
			printf("[%d] Stopped\t %s [%d]\n",i+1,arr[i].name,arr[i].spid);
		}
	}
	else if(strcmp(input_string,"fg") == 0)//Bring stopped job
	{
		kill(arr[ind-1].spid,SIGCONT);
		ind--;
		waitpid(arr[ind].spid,&status,WUNTRACED);
	}
	else if(strcmp(input_string,"bg") == 0)// Resume stopped job in background
	{
		signal(SIGCHLD,signal_handler);
		kill(arr[ind-1].spid,SIGCONT);
		ind--;
	}
}

/* Function to execute external Commands*/
void execute_external_commands(char *input_string)
{
	for (int i = strlen(input_string) - 1; i >= 0; i--)
	{
		if (input_string[i] == ' ')
		{
			input_string[i] = '\0';
		}
		else
		{
			break;
		}
	}
	int size=0;
	for(int i=0 ; input_string[i] ; i++)// Count number of arguments
	{
		if(input_string[i] == ' ' || input_string[i + 1] == '\0')
		{
			size++;
		}
	}
	char **argv = malloc((size+1) * sizeof(char*));//Allocate the memory dynamically
	int v=0;
	int p=0;

	char str[40];
	for(int i=0 ,j=0 ; ; i++)
	{
		if(input_string[i] == ' ' || input_string[i] == '\0')
		{
			if(j > 0)
			{
				str[j] = '\0';
				argv[v] = malloc(strlen(str) +1);
				strcpy(argv[v],str);
				v++;
				j=0;
				if(input_string[i] == '\0')
				{
					break;
				}
			}
		}
		else
		{
			str[j++] = input_string[i]; // store the character 
		}
	}
	argv[v] = '\0';
	for(int i=0 ; i<v ; i++)
	{
		if(strcmp(argv[i],"|") == 0)
		{
			p = 1;
			break;
		}
	}

	if (p == 0)
	{
		if (execvp(argv[0], argv) < 0) // Execute command
		{
			printf("Command not found\n");
		}
	}

	else // If pipe symbol found
	{
		int arr[v];
		int pipe_count = 0;
		int idx = 0;

		arr[idx++] = 0;

		for (int i = 0; i < v; i++) // Store indices of pipe symbols
		{
			if (strcmp(argv[i], "|") == 0)
			{
				argv[i] = NULL;
				arr[idx++] = i + 1;
				pipe_count++;
			}
		}

		int prev_fd = -1;
		int fd[2];

		for (int i = 0; i <= pipe_count; i++) // Loop through each command separated by pipe
		{
			if (i != pipe_count)
			{
				if (pipe(fd) == -1)
				{
					perror("pipe");
					exit(1);
				}
			}

			pid_t pid = fork(); // Create a new process

			if (pid == 0) // Child
			{
				if (prev_fd != -1)
				{
					dup2(prev_fd, 0);
					close(prev_fd);
				}

				if (i != pipe_count) // Not the last command
				{
					dup2(fd[1], 1);
					close(fd[0]);
					close(fd[1]);
				}

				execvp(argv[arr[i]], argv + arr[i]); // Execute command
				perror("execvp");
				exit(1);
			}

			// Parent
			if (prev_fd != -1)
				close(prev_fd);

			if (i != pipe_count) // Not the last command
			{
				close(fd[1]);
				prev_fd = fd[0];
			}
		}

		// Wait for all children
		for (int i = 0; i <= pipe_count; i++)
			wait(NULL);
	}


}

