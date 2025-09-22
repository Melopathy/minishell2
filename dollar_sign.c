#include "minishell.h"
#include "libft.h"

int	calc_pos_length_of_var(char *str, int j, int *pos_after_dollar)
{
	int		len;
	int		k;

	k = 0;
	len = 0;
	while (str[j] && str[j] != ' ' && str[j] != ',' && str[j] != '$'
		&& str[j] != '\\' && str[j] != '\'' && str[j] != '"')
	{
		if (str[j] == '{')
		{
			k = j + 1;
			*pos_after_dollar = k;
			while (str[k])
			{
				if (str[k] == '}')
					break ;
				k++;
			}
		}
		len++;
		j++;
	}
	if (k != 0)
		len = k - *pos_after_dollar;
	return (len);
}

// int		len;
// printf("var len is %d\n", var_len);
// len = calc_pos_length_of_var(str, j, &pos_after_dollar);
char	*fill_multi_vars(char *str, int i)
{
	int		pos_after_dollar;
	int		j;
	char	*var;
	int		var_len;

	j = i + 1;
	if (*(str + j) == '?' || ft_strnstr(str + j, "{?}", ft_strlen(str)))
		return (ft_strdup("?"));
	var_len = is_varname_format(str + j);
	if (!var_len)
		return (NULL);
	if (str[j] == '{')
		pos_after_dollar = j + 1;
	else
		pos_after_dollar = j;
	var = ft_substr(str, pos_after_dollar, var_len);
	return (var);
}

//  && 
// 	(ft_isalnum(str[i + 1]) || str[i + 1] == '_' || str[i + 1] == '?'
// 	|| (str[i + 1] == '{' && str[i + 2] == '?' && str[i + 3] == '}')))
// if (vars[k])
// 	printf("vars[k] is %s\n", vars[k]);
int	add_var_at(char **vars, int *k, char *str, int i)
{
	if (str[i + 1] >= '0' && str[i + 1] <= '9')
	{
		vars[*k] = ft_substr(str, i + 1, 1);
		if (!vars[*k])
			return (0);
	}
	else
	{
		vars[*k] = fill_multi_vars(str, i);
		if (!vars[*k])
			return (0);
	}
	(*k)++;
	return (1);
}

char	**find_dollar_sign(char *str, int nb_var)
{
	char	**vars;
	int		i;
	int		k;

	vars = malloc(sizeof(char *) * (nb_var + 1));
	if (!vars)
		return (NULL);
	i = 0;
	k = 0;
	while (str[i])
	{
		if (str[i] == '$' && str[i + 1])
		{
			if (!add_var_at(vars, &k, str, i))
			{
				free_vars_vals(vars, NULL);
				return (NULL);
			}
		}
		i++;
	}
	vars[k] = NULL;
	return (vars);
}

char	*check_same_var_in_varlist(char *var, t_varlist **head_var)
{
	t_varlist	*cur;
	char		*tmp;

	if (!var || !head_var || !*head_var)
		return (NULL);
	tmp = NULL;
	cur = *head_var;
	while (cur)
	{
		if (ft_strcmp(var, cur->var_data->var) == 0)
		{
			tmp = ft_strdup(cur->var_data->val);
			return (tmp);
		}
		cur = cur->next;
	}
	return (NULL);
}

int	get_vals_and_tot_len(char *str, char **vals, char **vars, t_varlist **hd_v)
{
	int		i;
	size_t	vars_len;
	size_t	vals_len;
	int		t_len;

	i = 0;
	vars_len = 0;
	vals_len = 0;
	while (vars[i])
	{
		vars_len += ft_strlen(vars[i]);
		vals[i] = check_same_var_in_varlist(vars[i], hd_v);
		if (!vals[i] && ft_strcmp(vars[i], "?") == 0)
			vals[i] = ft_itoa(g_exit_status);
		else if (!vals[i])
			vals[i] = ft_strdup("");
		vals_len += ft_strlen(vals[i]);
		i++;
	}
	vals[i] = NULL;
	t_len = ft_strlen(str) - if_dollar_sign(str) - vars_len + vals_len;
	return (t_len);
}

typedef struct s_params
{
	int		i;
	int		j;
	int		k;
	char	**vals;
}			t_params;

static void	copy_var(char *word, t_params *p)
{
	int	o;

	o = 0;
	while (p->vals[p->k][o])
		word[p->j++] = p->vals[p->k][o++];
	p->k++;
}

static void	handle_dollar(char *word, char *str, t_params *p, char **vars)
{
	int	k_before;

	p->i++;
	if (str[p->i] == '{')
		p->i++;
	if (vars[p->k])
	{
		k_before = p->k;
		copy_var(word, p);
		p->i += ft_strlen(vars[k_before]);
		if (str[p->i] == '}')
			p->i++;
	}
	else
	{
		word[p->j++] = '$';
	}
}

void	fill_wd_real_vals(char *word, char *str, char **vars, char **vals)
{
	t_params	p;

	p.i = 0;
	p.j = 0;
	p.k = 0;
	p.vals = vals;
	while (str[p.i])
	{
		if (str[p.i] == '$' && str[p.i + 1] && str[p.i + 1] != '$')
			handle_dollar(word, str, &p, vars);
		else
			word[p.j++] = str[p.i++];
	}
	word[p.j] = '\0';
}

typedef struct s_dollar_data
{
	int		nb_vars;
	char	**vars;
	char	**vals;
	char	*word;
	int		t_len;
}	t_dollar_data;

char	*reg_dollar_sign(char *str, t_varlist **head_var)
{
	t_dollar_data	data;

	data.nb_vars = if_dollar_sign(str);
	if (data.nb_vars == 0)
		return (ft_strdup(str));
	data.vars = find_dollar_sign(str, data.nb_vars);
	data.vals = malloc(sizeof(char *) * (data.nb_vars + 1));
	if (!data.vals)
		return (free_vars_vals(data.vars, NULL), NULL);
	data.t_len = get_vals_and_tot_len(str, data.vals, data.vars, head_var);
	data.word = malloc(sizeof(char) * (data.t_len + 1));
	if (!data.word)
		return (free_vars_vals(data.vars, data.vals), NULL);
	fill_wd_real_vals(data.word, str, data.vars, data.vals);
	free_vars_vals(data.vars, data.vals);
	return (data.word);
}
