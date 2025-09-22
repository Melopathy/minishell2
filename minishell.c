#include "minishell.h"
#include "libft.h"

static void	print_cmds_and_pipes(t_cmdlist *head)
{
	t_cmdlist	*cur;
	int			pipes;
	int			i;

	cur = head;
	pipes = 0;
	while (cur)
	{
		pipes++;
		if (!cur->command->args)
			printf("cur node has null data\n");
		else
		{
			i = 0;
			while (i < cur->command->argc)
			{
				printf("arg[%d]=%s\n", i, cur->command->args[i]);
				i++;
			}
		}
		cur = cur->next;
	}
	printf("pipe number is %d\n", pipes);
}

static void	print_tokens_and_count(t_token *tok)
{
	t_token	*cur;
	int		count;

	cur = tok;
	count = 0;
	while (cur)
	{
		count++;
		printf("cur_t type:%d, value:%s\n", cur->type, cur->value);
		cur = cur->next;
	}
	printf("token size is %d\n", count);
}

void	print_fill_result(t_varlist **head_var, t_cmdlist **head_cmd,
		t_token **tok)
{
	(void)head_var;
	print_cmds_and_pipes(*head_cmd);
	print_tokens_and_count(*tok);
}

static void	free_cmdlist_too(t_command *cmd)
{
	if (!cmd)
		return ;
	if (cmd->args)
	{
		while (cmd->argc >= 0)
			free(cmd->args[cmd->argc--]);
		free(cmd->args);
	}
	if (cmd->infile)
		free(cmd->infile);
	if (cmd->outfile)
		free(cmd->outfile);
	if (cmd->limiter)
		free(cmd->limiter);
	free(cmd);
}

void	free_cmdlist(t_cmdlist **head_cmd)
{
	t_cmdlist	*cur;
	t_cmdlist	*next;

	cur = *head_cmd;
	while (cur)
	{
		next = cur->next;
		free_cmdlist_too(cur->command);
		free(cur);
		cur = next;
	}
}

void	free_parser(t_parser *parser)
{
	t_token	*current;
	t_token	*next;

	if (!parser)
		return ;
	if (parser->input)
		free(parser->input);
	if (parser->error_msg)
		free(parser->error_msg);
	current = parser->tokens;
	while (current)
	{
		next = current->next;
		if (current->value)
			free(current->value);
		free(current);
		current = next;
	}
	free(parser);
}

t_parser	*init_parser(char *input)
{
	t_parser	*parser;

	parser = malloc(sizeof(t_parser));
	if (!parser)
		return (NULL);
	ft_memset(parser, 0, sizeof(t_parser));
	parser->input = ft_strdup(input);
	if (!parser->input)
	{
		free(parser);
		return (NULL);
	}
	parser->tokens = NULL;
	parser->current = NULL;
	parser->pos = 0;
	parser->error = 0;
	parser->error_msg = NULL;
	return (parser);
}

static int	handle_here_doc(t_cmdlist **head_cmd, t_pipex *pipe_data)
{
	if ((*head_cmd)->command->here_doc != 1)
		return (1);
	if (!execute_here_doc(head_cmd, pipe_data))
		return (0);
	return (1);
}

void	execute_cmd_or_cmds(t_varlist **head_var,
		t_cmdlist **head_cmd, t_pipex *pipe_data, t_parser *parser)
{
	if (if_pipex(head_cmd) > 1)
	{
		if (!handle_here_doc(head_cmd, pipe_data))
			return ;
		else if ((*head_cmd)->command->here_doc != 1)
			get_in_out_files_fd(head_cmd, pipe_data, parser);
		execute_pipeline(head_cmd, pipe_data, parser);
		if ((*head_cmd)->command->here_doc == 1)
			unlink("here.txt");
	}
	else
	{
		if (!handle_here_doc(head_cmd, pipe_data))
			return ;
		else if ((*head_cmd)->command->here_doc != 1)
			if (!get_in_out_files_fd(head_cmd, pipe_data, parser))
				return ;
		execute_single_cmd(head_var, (*head_cmd)->command, pipe_data, parser);
		if ((*head_cmd)->command->here_doc == 1)
			unlink("here.txt");
	}
}

int	parsing_minishell(char *input, t_parser **ps,
				t_cmdlist **hd_cmd, t_varlist **hd_var)
{
	*ps = init_parser(input);
	if (!*ps)
		return (0);
	*hd_cmd = parse_cmd_line(*ps, hd_var);
	if (!*hd_cmd)
	{
		ft_put_err_msg(*ps, NULL, NULL);
		free_parser(*ps);
		return (0);
	}
	return (1);
}

void	minishell(char *input, t_varlist **head_var, char **envp)
{
	t_parser	*parser;
	t_cmdlist	*head_cmd;
	t_pipex		*pipe_data;

	if (!input || !*input)
		return ;
	parser = NULL;
	if (!parsing_minishell(input, &parser, &head_cmd, head_var))
		return ;
	if ((ft_strchr(input, '=') && is_valide_varname(input)))
	{
		create_var_list_or_find_node(head_var, input, &head_cmd);
		return ;
	}
	pipe_data = malloc(sizeof(t_pipex));
	if (!pipe_data)
	{
		free_parser(parser);
		return ;
	}
	init_pipe_data(pipe_data, envp);
	execute_cmd_or_cmds(head_var, &head_cmd, pipe_data, parser);
	free_cmdlist(&head_cmd);
	free_parser(parser);
	free(pipe_data);
}
