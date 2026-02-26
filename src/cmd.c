// SPDX-License-Identifier: BSD-3-Clause

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>

#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "cmd.h"
#include "utils.h"

#define READ		0
#define WRITE		1

/**
 * Internal change-directory command.
 */
static bool shell_cd(word_t *dir)
{
	/* TODO: Execute cd. */
	if (dir == NULL)
		return 0;
	char *path = get_word(dir);

	if (chdir(path) != 0)
		return 1;

	return 0;
}

/**
 * Internal exit/quit command.
 */
static int shell_exit(void)
{
	/* TODO: Execute exit/quit. */

	return SHELL_EXIT; /* TODO: Replace with actual exit code. */
}

/**
 * Parse a simple command (internal, environment variable assignment,
 * external command).
 */
static int parse_simple(simple_command_t *s, int level, command_t *father)
{
	/* TODO: Sanity checks. */
	if (s == NULL)
		return 0;

	/* TODO: If builtin command, execute the command. */
	char *v = get_word(s->verb);

	if (!strcmp(v, "cd")) {
		if (s->out) {
			char *path = get_word(s->out);
			int f = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);

			close(f);
		}
		int x = shell_cd(s->params);

		return x;
	}
	if (!strcmp(v, "exit") || !strcmp(v, "quit")) {
		int x = shell_exit();
		return x;
	}

	/* TODO: If variable assignment, execute the assignment and return
	 * the exit status.
	 */

	if (strchr(v, '=')) {
		char *save;
		char *variable = strtok_r(v, "=", &save);
		char *value = strtok_r(NULL, "=", &save);

		if (variable && value)
			setenv(variable, value, 1);
		return 0;
	}

	/* TODO: If external command:
	 *   1. Fork new process
	 *     2c. Perform redirections in child
	 *     3c. Load executable in child
	 *   2. Wait for child
	 *   3. Return exit status
	 */

	pid_t p = fork();

	if (p == 0) {
		if (s->in) {
			char *path = get_word(s->in);
			int f = open(path, O_RDONLY);

			dup2(f, STDIN_FILENO);
			close(f);
		}
		if (s->out) {
			int f;
			char *path_out = get_word(s->out);
			char *path_err = get_word(s->err);

			if (s->io_flags && IO_OUT_APPEND)
				f = open(path_out, O_WRONLY | O_CREAT | O_APPEND, 0644);
			else
				f = open(path_out, O_WRONLY | O_CREAT | O_TRUNC, 0644);
			dup2(f, STDOUT_FILENO);
			close(f);
			if (s->err && !strcmp(path_out, path_err))
				dup2(STDOUT_FILENO, STDERR_FILENO);
		}
		if (s->err && (!s->out || strcmp(get_word(s->out), get_word(s->err)))) {
			int f;
			char *path = get_word(s->err);

			if (s->io_flags && IO_ERR_APPEND)
				f = open(path, O_WRONLY | O_CREAT | O_APPEND, 0644);
			else
				f = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
			dup2(f, STDERR_FILENO);
			close(f);
		}
		int argc = 0;
		char **argv = get_argv(s, &argc);

		execvp(v, argv);
		fprintf(stderr, "Execution failed for '%s'\n", v);
		exit(1);
	}
	int status;

	waitpid(p, &status, 0);
	if (WIFEXITED(status))
		return WEXITSTATUS(status);

	return 0; /* TODO: Replace with actual exit status. */
}

/**
 * Process two commands in parallel, by creating two children.
 */
static bool run_in_parallel(command_t *cmd1, command_t *cmd2, int level,
		command_t *father)
{
	/* TODO: Execute cmd1 and cmd2 simultaneously. */
	pid_t p1, p2;

	p1 = fork();
	if (p1 == 0) {
		int x = parse_command(cmd1, level, father);

		exit(x);
	}
	p2 = fork();
	if (p2 == 0) {
		int x = parse_command(cmd2, level, father);

		exit(x);
	}
	int status;

	waitpid(p1, &status, 0);
	waitpid(p2, &status, 0);

	return 0; /* TODO: Replace with actual exit status. */
}

/**
 * Run commands by creating an anonymous pipe (cmd1 | cmd2).
 */
static bool run_on_pipe(command_t *cmd1, command_t *cmd2, int level,
		command_t *father)
{
	/* TODO: Redirect the output of cmd1 to the input of cmd2. */
	int pipefd[2];

	if (pipe(pipefd) < 0)
		return 1;
	pid_t p1, p2;

	p1 = fork();
	if (p1 == 0) {
		close(pipefd[READ]);
		dup2(pipefd[WRITE], STDOUT_FILENO);
		close(pipefd[WRITE]);
		int x = parse_command(cmd1, level + 1, father);

		exit(x);
	}
	p2 = fork();
	if (p2 == 0) {
		close(pipefd[WRITE]);
		dup2(pipefd[READ], STDIN_FILENO);
		close(pipefd[READ]);
		int x = parse_command(cmd2, level + 1, father);

		exit(x);
	}

	close(pipefd[READ]);
	close(pipefd[WRITE]);
	int status;

	waitpid(p2, &status, 0);
	waitpid(p1, NULL, 0);

	if (WIFEXITED(status))
		return WEXITSTATUS(status);

	return true; /* TODO: Replace with actual exit status. */
}

/**
 * Parse and execute a command.
 */
int parse_command(command_t *c, int level, command_t *father)
{
	/* TODO: sanity checks */
	int x = 0;

	if (c->op == OP_NONE) {
		/* TODO: Execute a simple command. */
		x = parse_simple(c->scmd, level, father);
		return x; /* TODO: Replace with actual exit code of command. */
	}

	switch (c->op) {
	case OP_SEQUENTIAL:
		/* TODO: Execute the commands one after the other. */
		parse_command(c->cmd1, level + 1, c);
		x = parse_command(c->cmd2, level + 1, c);
		break;

	case OP_PARALLEL:
		/* TODO: Execute the commands simultaneously. */
		x = run_in_parallel(c->cmd1, c->cmd2, level + 1, c);
		break;

	case OP_CONDITIONAL_NZERO:
		/* TODO: Execute the second command only if the first one
		 * returns non zero.
		 */
		x = parse_command(c->cmd1, level + 1, c);
		if (x)
			x = parse_command(c->cmd2, level + 1, c);
		break;

	case OP_CONDITIONAL_ZERO:
		/* TODO: Execute the second command only if the first one
		 * returns zero.
		 */
		x = parse_command(c->cmd1, level + 1, c);
		if (!x)
			x = parse_command(c->cmd2, level + 1, c);
		break;

	case OP_PIPE:
		/* TODO: Redirect the output of the first command to the
		 * input of the second.
		 */
		x = run_on_pipe(c->cmd1, c->cmd2, level + 1, c);
		break;

	default:
		return SHELL_EXIT;
	}

	return x; /* TODO: Replace with actual exit code of command. */
}
