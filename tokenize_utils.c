#include "minishell.h"
#include "libft.h"

int	if_quote(char *str)
{
	int		i;
	char	ch;

	i = 0;
	while (str[i] && str[i] != '\'' && str[i] != '"')
		i++;
	if (str[i] == '\'' || str[i] == '"')
	{
		ch = str[i];
		i++;
	}
	else
		return (0);
	while (str[i] && str[i] != ch)
		i++;
	if (str[i] == ch)
		return ((int)ch);
	if (!str[i])
		return (-1);
	return (0);
}

void	free_token_list(t_token **head)
{
	t_token	*cur;
	t_token	*next;

	cur = *head;
	while (cur && cur->next)
	{
		next = cur->next;
		if (cur->value)
			free(cur->value);
		free(cur);
		cur = next;
	}
	*head = NULL;
}

char	*extract_exit_code(char *str)
{
	char	*exit_code;
	int		first_len;
	char	*first;
	char	*tmp;
	char	*last;

	exit_code = ft_strdup("");
	first_len = ft_strnstr(str, "$?", ft_strlen(str)) - str;
	first = ft_substr(str, 0, first_len);
	exit_code = ft_strjoin(exit_code, first);
	tmp = ft_itoa(g_exit_status);
	exit_code = ft_strjoin(exit_code, tmp);
	last = ft_substr(str, first_len + 2,
			ft_strlen(str) - (first_len + 2));
	exit_code = ft_strjoin(exit_code, last);
	free(str);
	str = exit_code;
	free(first);
	free(last);
	return (str);
}

typedef struct s_expand_ctx
{
	const char	*value;
	char		*buf;
	int			len;
	int			i;
	int			state;
	t_varlist	**head_var;
}	t_expand_ctx;

static int	handle_backslash(t_expand_ctx *c)
{
	c->i++;
	if (c->value[c->i])
	{
		c->buf[c->len++] = c->value[c->i++];
		return (1);
	}
	printf("incorrect syntaxe\n");
	return (0);
}

static int	expand_dollar(t_expand_ctx *c)
{
	int		k;
	int		j;
	char	*tmp;
	char	*expanded;
	size_t	el;

	k = c->i;
	j = 0;
	tmp = malloc(sizeof(char) * (ft_strlen(c->value) * 2 + 1));
	if (!tmp)
		return (0);
	while (c->value[k] && c->value[k] != '\'' && c->value[k] != '"')
		tmp[j++] = c->value[k++];
	tmp[j] = '\0';
	expanded = reg_dollar_sign(tmp, c->head_var);
	if (!expanded)
		expanded = ft_strdup("");
	el = ft_strlen(expanded);
	ft_memcpy(c->buf + c->len, expanded, el);
	c->len += (int)el;
	c->i += (int)ft_strlen(tmp);
	free(expanded);
	free(tmp);
	return (1);
}

static int	handle_state0(t_expand_ctx *c)
{
	if (c->value[c->i] == '\'')
	{
		c->state = 1;
		c->i++;
	}
	else if (c->value[c->i] == '\"')
	{
		c->state = 2;
		c->i++;
	}
	else if (c->value[c->i] == '$')
	{
		if (!expand_dollar(c))
			return (0);
	}
	else if (c->value[c->i] == '\\')
	{
		if (!handle_backslash(c))
			return (0);
	}
	else
		c->buf[c->len++] = c->value[c->i++];
	return (1);
}

static int	handle_state1(t_expand_ctx *c)
{
	if (c->value[c->i] == '\'')
	{
		c->state = 0;
		c->i++;
	}
	else
		c->buf[c->len++] = c->value[c->i++];
	return (1);
}

static int	handle_state2(t_expand_ctx *c)
{
	if (c->value[c->i] == '"')
	{
		c->state = 0;
		c->i++;
	}
	else if (c->value[c->i] == '\\'
		&& (c->value[c->i + 1] == '\\'
			|| c->value[c->i + 1] == '$'
			|| c->value[c->i + 1] == '"'))
	{
		c->i++;
		c->buf[c->len++] = c->value[c->i++];
	}
	else if (c->value[c->i] == '$')
	{
		if (!expand_dollar(c))
			return (0);
	}
	else
		c->buf[c->len++] = c->value[c->i++];
	return (1);
}

static int	process_step(t_expand_ctx *c)
{
	if (c->state == 0)
		return (handle_state0(c));
	if (c->state == 1)
		return (handle_state1(c));
	return (handle_state2(c));
}

char	*extract_value_if_sign(char *value, t_varlist **head_var)
{
	t_expand_ctx	c;

	c.buf = malloc(sizeof(char) * (ft_strlen(value) * 2 + 1));
	if (!c.buf)
		return (NULL);
	c.value = value;
	c.head_var = head_var;
	c.len = 0;
	c.i = 0;
	c.state = 0;
	while (c.value[c.i])
	{
		if (!process_step(&c))
		{
			free(c.buf);
			return (NULL);
		}
	}
	c.buf[c.len] = '\0';
	return (c.buf);
}
