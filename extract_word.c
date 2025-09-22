#include "minishell.h"
#include "libft.h"

char	*extract_if_slash(char *buf, t_parser *parser, int *len)
{
	parser->pos++;
	if (!parser->input[parser->pos])
	{
		set_error(parser, "incorrect syntaxe", 1);
		return (NULL);
	}
	if (parser->input[parser->pos])
		buf[(*len)++] = parser->input[parser->pos++];
	return (buf);
}

static t_handle_qt	*begin_single_quote(t_parser *parser, int *len)
{
	t_handle_qt	*node;

	node = new_handler_node(parser->pos);
	if (!node)
		return (NULL);
	node->start_qt_input = parser->pos;
	node->start_qt_buf = *len;
	parser->pos++;
	return (node);
}

static int	end_single_quote(t_parser *parser, int *len,
				t_handle_qt *node, t_handle_qt **handler)
{
	node->end_qt_input = parser->pos;
	node->end_qt_buf = (*len) - 1;
	if (parser->input[parser->pos] != '\'')
	{
		free(node);
		set_error(parser, "unclosed quote", 1);
		return (0);
	}
	node->part = ft_substr(parser->input,
			node->start_qt_input + 1,
			node->end_qt_input - node->start_qt_input - 1);
	if (!node->part)
		node->part = ft_strdup("\n");
	parser->pos++;
	add_handler_lst_back(handler, node);
	return (1);
}

char	*extract_if_single_quote(char *buf, t_parser *parser,
		int *len, t_handle_qt **handler)
{
	t_handle_qt	*node;

	node = begin_single_quote(parser, len);
	if (!node)
		return (NULL);
	while (parser->input[parser->pos] && parser->input[parser->pos] != '\'')
		buf[(*len)++] = parser->input[parser->pos++];
	if (!end_single_quote(parser, len, node, handler))
		return (NULL);
	return (buf);
}

static t_handle_qt	*begin_double_quote(t_parser *parser, int *len)
{
	t_handle_qt	*node;

	node = new_handler_node(parser->pos);
	if (!node)
		return (NULL);
	node->start_qt_input = parser->pos;
	node->start_qt_buf = *len;
	parser->pos++;
	return (node);
}

static void	dquote_content(char *buf, t_parser *parser,
				int *len, t_handle_qt *node)
{
	while (parser->input[parser->pos]
		&& parser->input[parser->pos] != '"')
	{
		if (parser->input[parser->pos] == '\\'
			&& (parser->input[parser->pos + 1] == '"'
				|| parser->input[parser->pos + 1] == '\\'
				|| parser->input[parser->pos + 1] == '$'))
		{
			parser->pos++;
			buf[(*len)++] = parser->input[parser->pos++];
		}
		else
		{
			if (parser->input[parser->pos] == '$')
				node->dollar++;
			buf[(*len)++] = parser->input[parser->pos++];
		}
	}
}

static int	end_double_quote(t_parser *parser, int *len,
				t_handle_qt *node, t_handle_qt **handler)
{
	node->end_qt_input = parser->pos;
	node->end_qt_buf = (*len) - 1;
	if (parser->input[parser->pos] == '"')
	{
		node->part = ft_substr(parser->input,
				node->start_qt_input + 1,
				node->end_qt_input - node->start_qt_input - 1);
		if (!node->part)
			node->part = ft_strdup("\n");
		parser->pos++;
		add_handler_lst_back(handler, node);
		return (1);
	}
	if (!parser->input[parser->pos])
	{
		free(node);
		set_error(parser, "incorrect syntaxe", 1);
		return (0);
	}
	return (1);
}

char	*extract_if_double_quote(char *buf, t_parser *parser,
				int *len, t_handle_qt **handler)
{
	t_handle_qt	*node;

	node = begin_double_quote(parser, len);
	if (!node)
		return (NULL);
	dquote_content(buf, parser, len, node);
	if (!end_double_quote(parser, len, node, handler))
		return (NULL);
	return (buf);
}

int	is_separator(char c)
{
	return (c == ' ' || c == '\t' || c == '\n'
		|| c == '|' || c == '<' || c == '>'
		|| c == '&' || c == ';'
		|| c == '(' || c == ')');
}

char	*extract_by_slash_quotes(t_parser *parser, int *len, char *buf)
{
	if (parser->input[parser->pos] == '$'
		&& (parser->input[parser->pos + 1] == '"'
			|| parser->input[parser->pos + 1] == '\''))
	{
		parser->pos++;
		while (parser->input[parser->pos] && parser->input[parser->pos] != '"'
			&& parser->input[parser->pos] != '\'')
			buf[(*len)++] = parser->input[parser->pos++];
	}
	return (buf);
}

static int	extract_bis(char *buf, t_parser *parser,
		int *len, t_handle_qt **handler)
{
	char	c;

	c = parser->input[parser->pos];
	if (c == '\\')
		return (!!extract_if_slash(buf, parser, len));
	if (c == '\'')
		return (!!extract_if_single_quote(buf, parser, len, handler));
	if (c == '"')
		return (!!extract_if_double_quote(buf, parser, len, handler));
	buf[(*len)++] = parser->input[parser->pos++];
	return (1);
}

char	*extract_by_type_sign(char *buf,
				t_parser *parser, t_handle_qt **handler)
{
	int	len;

	len = 0;
	while (parser->input[parser->pos]
		&& !is_separator(parser->input[parser->pos]))
	{
		if (!extract_bis(buf, parser, &len, handler))
			return (NULL);
	}
	buf[len] = '\0';
	return (buf);
}

int	if_still_space(char *res)
{
	int	i;

	i = 0;
	while (res[i])
	{
		if (!ft_isalnum(res[i]) && res[i] != ' ')
			return (0);
		else if (res[i] == ' ')
			return (1);
		i++;
	}
	return (0);
}

static void	add_part(const char *start_ptr, int len,
				char **res, t_varlist **head_var)
{
	char	*part;

	if (len <= 0)
		return ;
	part = ft_substr(start_ptr, 0, len);
	if (!part)
		return ;
	handler_dollar_in_word(part, res, head_var);
}

static void	add_rest(const char *start_ptr,
				char **res, t_varlist **head_var)
{
	char	*part;

	if (!*start_ptr)
		return ;
	part = ft_strdup(start_ptr);
	if (!part)
		return ;
	handler_dollar_in_word(part, res, head_var);
}

static char	*finish_word(char *buf, t_handle_qt **handler, char *res)
{
	free(buf);
	free_handler_lst(handler);
	return (res);
}

char	*extract_word(t_parser *parser, t_varlist **head_var)
{
	char			*buf;
	t_handle_qt		*handler;
	t_handle_qt		*cur;
	int				last_pos;
	char			*res;

	handler = NULL;
	if (!init_buf_for_extract(&buf, parser, &handler))
		return (NULL);
	last_pos = 0;
	res = ft_strdup("");
	cur = handler;
	while (cur)
	{
		if (cur->start_qt_buf > last_pos)
			add_part(&buf[last_pos],
				cur->start_qt_buf - last_pos, &res, head_var);
		extract_word_front(cur, &res, parser, head_var);
		last_pos = cur->end_qt_buf + 1;
		cur = cur->next;
	}
	if (last_pos < (int)ft_strlen(buf))
		add_rest(&buf[last_pos], &res, head_var);
	return (finish_word(buf, &handler, res));
}
