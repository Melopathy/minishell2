#include "minishell.h"
#include "libft.h"

int	count_size_of_envp(char **envp)
{
	int	size;

	size = 0;
	while (envp[size])
		size++;
	return (size);
}

static t_varlist	*dup_var_node(t_varlist *src)
{
	t_varlist	*node;

	node = malloc(sizeof(*node));
	if (!node)
		return (NULL);
	node->var_data = malloc(sizeof(*node->var_data));
	if (!node->var_data)
	{
		free(node);
		return (NULL);
	}
	node->var_data->var = ft_strdup(src->var_data->var);
	node->var_data->val = ft_strdup(src->var_data->val);
	node->var_data->exported = src->var_data->exported;
	node->next = NULL;
	return (node);
}

static void	print_if_exported(t_varlist *n)
{
	if (n->var_data->exported == 1)
		printf("declare -x %s=\"%s\"\n",
			n->var_data->var, n->var_data->val);
}

void	print_all_variable_in_list(t_varlist **head)
{
	t_varlist	*cur;
	t_varlist	*export_head;
	t_varlist	*node;

	cur = *head;
	export_head = NULL;
	while (cur)
	{
		node = dup_var_node(cur);
		if (!node)
			return ;
		add_var_lst_order(&export_head, node);
		cur = cur->next;
	}
	cur = export_head;
	while (cur)
	{
		print_if_exported(cur);
		cur = cur->next;
	}
	clean_var_list(&export_head);
}

void	init_varnode_vardata_for_ev(t_varlist **var_node)
{
	*var_node = malloc(sizeof(t_varlist));
	if (!*var_node)
		return ;
	ft_memset(*var_node, 0, sizeof(t_varlist));
	(*var_node)->var_data = malloc(sizeof(t_variable));
	if (!(*var_node)->var_data)
	{
		free((*var_node));
		return ;
	}
	ft_memset((*var_node)->var_data, 0, sizeof(t_variable));
	(*var_node)->var_data->exported = 1;
}

void	create_var_list_for_ev(t_varlist **head, char *input)
{
	t_varlist	*var_node;
	int			len;
	int			i;

	init_varnode_vardata_for_ev(&var_node);
	var_node->var_data->var = if_variable_var(input);
	if (!var_node->var_data->var)
		return ;
	i = 0;
	len = 0;
	while (input[i] && input[i] != '=')
		i++;
	while (input[i])
	{
		len++;
		i++;
	}
	var_node->var_data->val = malloc(sizeof(char) * (len + 1));
	if (!var_node->var_data->val)
		return ;
	fill_var_value(input, var_node->var_data->var, var_node->var_data->val);
	var_node->next = NULL;
	add_var_lst_back(head, var_node);
}
