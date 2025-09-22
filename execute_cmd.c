#include "minishell.h"
#include "libft.h"

char	**extract_path(t_varlist **head_var)
{
	t_varlist	*cur;
	char		**ev_path;

	cur = *head_var;
	while (cur)
	{
		if (ft_strcmp("PATH", cur->var_data->var) == 0)
		{
			ev_path = find_sign_then_split(cur->var_data->val);
			if (!ev_path)
			{
				perror("Extract path no success");
				free_split(ev_path);
				return (NULL);
			}
			return (ev_path);
		}
		cur = cur->next;
	}
	return (NULL);
}

char	*get_path_after_join(char **args, char **ev_path, int i)
{
	char	*temp;
	char	*path;

	temp = NULL;
	path = NULL;
	temp = ft_strjoin("/", args[0]);
	if (!temp)
	{
		free_split(ev_path);
		return (NULL);
	}
	path = ft_strjoin(ev_path[i], temp);
	free(temp);
	return (path);
}

char	*find_exe_path(char **args, t_varlist **head_var)
{
	char	**ev_path;
	char	*path;
	char	*exe_path;
	int		i;

	ev_path = extract_path(head_var);
	if (!ev_path)
		return (NULL);
	i = 0;
	while (ev_path[i])
	{
		path = get_path_after_join(args, ev_path, i);
		if (path && access(path, X_OK) == 0)
		{
			exe_path = ft_strdup(path);
			free(path);
			free_split(ev_path);
			return (exe_path);
		}
		free(path);
		i++;
	}
	free_split(ev_path);
	return (NULL);
}

void	die(t_parser *p, char *msg, char *arg, int code)
{
	set_error(p, msg, code);
	ft_put_err_msg(p, NULL, arg);
	exit(code);
}

static char	*resolve_exe_path(t_command *cmd, t_varlist **head_var,
		t_parser *p, int *slash)
{
	int	empty;

	empty = 0;
	if (!cmd->args[0])
		empty = 1;
	*slash = 0;
	if (if_slash(cmd->args[empty]) > 0)
		*slash = 1;
	if (*slash)
	{
		if (access(cmd->args[empty], X_OK) == 0)
			return (ft_strdup(cmd->args[empty]));
		if (access(cmd->args[empty], F_OK) == 0)
			die(p, "Permission denied", cmd->args[empty], 126);
		return (NULL);
	}
	return (find_exe_path(cmd->args, head_var));
}

void	execute_cmd(t_varlist **head_var, t_command *command,
		char **ev, t_parser *parser)
{
	char	*exe_path;
	int		empty;
	int		slash;

	if (!command->cmd)
		exit(0);
	empty = 0;
	if (!command->args[0])
		empty = 1;
	if (!command->args[empty])
		exit(0);
	if (if_buildin(command->args[empty]))
	{
		g_exit_status = exec_bi(head_var, command, ev, 1);
		exit(g_exit_status);
	}
	exe_path = resolve_exe_path(command, head_var, parser, &slash);
	if (slash && !exe_path)
		die(parser, "No such file or directory", command->args[empty], 127);
	if (!exe_path)
		die(parser, "command not found", command->args[empty], 127);
	execve(exe_path, command->args, ev);
	free(exe_path);
	die(parser, "Is a directory", command->args[empty], 126);
}

int	check_cmd_conditions(t_command *cmd, t_parser *parser)
{
	t_redir	*tmp;

	if (!cmd)
		return (1);
	if (cmd->cmd && !*cmd->cmd)
		return (1);
	if (!cmd->args || !cmd->args[0])
		return (1);
	if (cmd->invalid_in)
	{
		ft_put_err_msg(parser, NULL, cmd->infile);
		return (1);
	}
	tmp = cmd->outfile;
	while (tmp && tmp->next)
	{
		if (tmp->invalid)
		{
			ft_put_err_msg(parser, NULL, tmp->name);
			return (1);
		}
		tmp = tmp->next;
	}
	return (0);
}

void	apply_pipe_fds(int fds[2])
{
	if (fds[0] != -1)
	{
		dup2(fds[0], STDIN_FILENO);
		close(fds[0]);
	}
	if (fds[1] != -1)
	{
		dup2(fds[1], STDOUT_FILENO);
		close(fds[1]);
	}
}

static void	exec_builtin_parent(t_varlist **head_var, t_command *cmd,
				t_pipex *pipe_data)
{
	int	saved_out;
	int	saved_in;

	saved_out = dup(STDOUT_FILENO);
	saved_in = dup(STDIN_FILENO);
	apply_pipe_fds(pipe_data->f_fds);
	g_exit_status = exec_bi(head_var, cmd, pipe_data->envp, 0);
	dup2(saved_out, STDOUT_FILENO);
	dup2(saved_in, STDIN_FILENO);
	close(saved_out);
	close(saved_in);
}

void	run_child(t_varlist **head_var, t_command *cmd,
		t_pipex *pipe_data, t_parser *parser)
{
	apply_pipe_fds(pipe_data->f_fds);
	execute_cmd(head_var, cmd, pipe_data->envp, parser);
}

void	run_parent(pid_t pid)
{
	int	status;

	waitpid(pid, &status, 0);
	update_exit_status(status);
}

void	execute_single_cmd(t_varlist **head_var, t_command *cmd,
		t_pipex *pipe_data, t_parser *parser)
{
	pid_t	pid;

	if (check_cmd_conditions(cmd, parser))
		return ;
	if (if_buildin(cmd->args[0]))
	{
		exec_builtin_parent(head_var, cmd, pipe_data);
		return ;
	}
	pid = fork();
	if (pid < 0)
	{
		perror("fork failed");
		g_exit_status = 1;
		return ;
	}
	if (pid == 0)
		run_child(head_var, cmd, pipe_data, parser);
	else
		run_parent(pid);
}
