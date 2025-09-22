#include "minishell.h"
#include "libft.h"

int	creat_write_in_tmp_file(t_command *cmd)
{
	char	*limiter;
	int		tmpfile;
	char	*line;

	limiter = cmd->limiter;
	tmpfile = open("here.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (tmpfile < 0)
		return (tmpfile);
	line = get_next_line(0);
	while (line)
	{
		if (ft_strncmp(limiter, line, ft_strlen(limiter)) == 0
			&& line[ft_strlen(limiter)] == '\n')
		{
			free(line);
			break ;
		}
		write(tmpfile, line, ft_strlen(line));
		free(line);
		line = get_next_line(0);
	}
	return (tmpfile);
}

t_cmdlist	*last_cmd(t_cmdlist *c)
{
	while (c && c->next)
		c = c->next;
	return (c);
}

int	open_last_outfile(t_redir *out)
{
	while (out->next)
		out = out->next;
	if (out->append == 1)
		return (open(out->name, O_WRONLY | O_CREAT | O_APPEND, 0644));
	return (open(out->name, O_WRONLY | O_CREAT | O_TRUNC, 0644));
}

int	set_out_fd(t_cmdlist *last, t_pipex *pipe_data)
{
	if (!last->command->outfile)
		return (1);
	pipe_data->f_fds[1] = open_last_outfile(last->command->outfile);
	return (pipe_data->f_fds[1] >= 0);
}

static int	make_and_open_tmp(t_command *cmd)
{
	int	tmp;

	tmp = creat_write_in_tmp_file(cmd);
	if (tmp < 0)
		return (-1);
	close(tmp);
	return (open("here.txt", O_RDONLY));
}

int	set_in_fd(t_command *first_cmd, int tmpfd,
				t_pipex *pipe_data)
{
	if (tmpfd < 0)
		return (0);
	if (first_cmd->infile)
	{
		close(tmpfd);
		pipe_data->f_fds[0] = open(first_cmd->infile, O_RDONLY);
		return (pipe_data->f_fds[0] >= 0);
	}
	pipe_data->f_fds[0] = tmpfd;
	return (1);
}

int	execute_here_doc(t_cmdlist **head_cmd, t_pipex *pipe_data)
{
	t_cmdlist	*first;
	t_cmdlist	*last;
	int			tmpfile;

	first = *head_cmd;
	last = last_cmd(*head_cmd);
	if (!set_out_fd(last, pipe_data))
		return (0);
	tmpfile = make_and_open_tmp(first->command);
	if (!set_in_fd(first->command, tmpfile, pipe_data))
		return (0);
	return (1);
}
