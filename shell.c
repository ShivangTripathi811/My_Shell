#include  <stdio.h>
#include  <sys/types.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include<wait.h>
#include <signal.h>
#include <fcntl.h>

#define MAX_INPUT_SIZE 1024
#define MAX_TOKEN_SIZE 64
#define MAX_NUM_TOKENS 64

/* Splits the string by space and returns the array of tokens
*
*/
char **tokenize(char *line)
{
  char **tokens = (char **)malloc(MAX_NUM_TOKENS * sizeof(char *));
  char *token = (char *)malloc(MAX_TOKEN_SIZE * sizeof(char));
  int i, tokenIndex = 0, tokenNo = 0;

  for(i =0; i < strlen(line); i++){

    char readChar = line[i];

    if (readChar == ' ' || readChar == '\n' || readChar == '\t'){
      token[tokenIndex] = '\0';
      if (tokenIndex != 0){
	tokens[tokenNo] = (char*)malloc(MAX_TOKEN_SIZE*sizeof(char));
	strcpy(tokens[tokenNo++], token);
	tokenIndex = 0; 
      }
    } else {
      token[tokenIndex++] = readChar;
    }
  }
 
  free(token);
  tokens[tokenNo] = NULL ;
  return tokens;
}


void handler(int sig) {
    printf("\nExiting shell...\n");
    exit(0);
}


int main(int argc, char* argv[]) {
	char  line[MAX_INPUT_SIZE];            
	char  **tokens;              
	int i;

	signal(SIGINT,handler);
	while(1) {			
		/* BEGIN: TAKING INPUT */
		bzero(line, sizeof(line));
		printf("%% ");
		scanf("%[^\n]", line);
		// line[strcspn(line, "\n")] = '\0';
		getchar();
		

		// printf("Command entered: %s (remove this debug output later)\n", line);
		/* END: TAKING INPUT */

		line[strlen(line)] = '\n'; //terminate with new line

		tokens = tokenize(line);
   
       //do whatever you want with the commands, here we just print them
	   	if (strcmp(tokens[0],"cd")==0){
			if (tokens[1]==NULL){
				printf("missing directory\n");
			}else{
				if (chdir(tokens[1])<0){
					perror("cd failed");
					break;
				}
			}
			continue;
		}


		// background start
		int background = 0;



		for (i = 0; tokens[i] != NULL; i++);

		if (i > 0 && strcmp(tokens[i-1], "&") == 0) {
			background = 1;
			tokens[i-1] = NULL;  // remove '&'
		}

		//end

		// redir start

		char* outfile=NULL;
		char* infile=NULL;

		for (i=0;tokens[i]!=NULL;i++){
			if (strcmp(tokens[i],">")==0){
				outfile=tokens[i+1];
				tokens[i]=NULL;
			}else if (strcmp(tokens[i],"<")==0){
				infile=tokens[i+1];
				tokens[i]=NULL;
			}
		}
 
		// end
		

		
		// printf("found token %s (remove this debug output later)\n", tokens[i]);
		if (tokens[0]==NULL){
			continue;
		}
		if (strcmp(tokens[0],"shexit")==0){
			exit(0);
		}
		// -------- MULTI PIPE START --------

		int pipe_count = 0;

		// count pipes
		for (i = 0; tokens[i] != NULL; i++) {
			if (strcmp(tokens[i], "|") == 0)
				pipe_count++;
		}

		if (pipe_count > 0) {

			int cmd_count = pipe_count + 1;
			char **cmds[cmd_count];

			// split commands
			int idx = 0;
			cmds[idx++] = tokens;

			for (i = 0; tokens[i] != NULL; i++) {
				if (strcmp(tokens[i], "|") == 0) {
					tokens[i] = NULL;
					cmds[idx++] = &tokens[i + 1];
				}
			}

			// create pipes
			int pipes[pipe_count][2];
			for (i = 0; i < pipe_count; i++) {
				pipe(pipes[i]);
			}

			// create processes
			for (i = 0; i < cmd_count; i++) {

				if (fork() == 0) {

					// input from previous pipe
					if (i > 0) {
						dup2(pipes[i-1][0], STDIN_FILENO);
					}

					// output to next pipe
					if (i < pipe_count) {
						dup2(pipes[i][1], STDOUT_FILENO);
					}

					// close all pipes
					for (int j = 0; j < pipe_count; j++) {
						close(pipes[j][0]);
						close(pipes[j][1]);
					}

					execvp(cmds[i][0], cmds[i]);
					perror("exec failed");
					exit(1);
				}
			}

			// parent closes pipes
			for (i = 0; i < pipe_count; i++) {
				close(pipes[i][0]);
				close(pipes[i][1]);
			}

			// wait for all children
			for (i = 0; i < cmd_count; i++) {
				wait(NULL);
			}

			continue;  // skip normal fork
		}

		// -------- MULTI PIPE END --------

		pid_t pid= fork();
		
		if (pid==0){
			
			if (outfile){
				
				int fd=open(outfile, O_WRONLY | O_CREAT | O_TRUNC, 0644);
				if (fd < 0) {
					perror("open failed");
					exit(1);
				}
				dup2(fd, STDOUT_FILENO);
				close(fd);
				
			}
			if (infile){
				int fd=open(infile, O_RDONLY);
				if (fd < 0) {
					perror("open failed");
					exit(1);
				}
				dup2(fd, STDIN_FILENO);
				close(fd);
				
			}
			execvp(tokens[0],tokens);
			printf("command failed\n");
			exit(1);
		}else if (pid>0){
			if (!background){
				wait(NULL);
			}else{
				printf("Process running in background, PID: %d\n", pid);
				continue;
			}
		}else{
			perror("fork failed\n");
		}

	
       
		// Freeing the allocated memory	
		for(i=0;tokens[i]!=NULL;i++){
			free(tokens[i]);
		}
		free(tokens);

	}
	return 0;
}
