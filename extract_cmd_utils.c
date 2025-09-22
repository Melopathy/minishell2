#include "minishell.h"
#include "libft.h"

int	if_slash_trans(char *str)
{
	int	i;
	int	count;

	count = 0;
	i = 0;
	while (str[i])
	{
		if (str[i] == '\\')
			count++;
		i++;
	}
	return (count);
}

char	*copy_str_without_slash(char *dest, char *src, int len)
{
	int	i;
	int	j;

	j = 0;
	i = 0;
	while (i < len)
	{
		if (src[i] == '\\')
			i++;
		else
		{
			dest[j] = src[i];
			j++;
			i++;
		}
	}
	dest[j] = '\0';
	return (dest);
}

char	*dup_str_without_slash(char *src, int len)
{
	char	*dest;

	dest = malloc(sizeof(char) * (len + 1));
	if (!dest)
		return (NULL);
	copy_str_without_slash(dest, src, len);
	return (dest);
}

char	*find_words_in_slash(char *content)
{
	int		i;
	int		start;
	size_t	len;
	char	*str;

	len = ft_strlen(content);
	i = 0;
	str = NULL;
	start = 0;
	while (i < (int)len && content[i] != '\\')
		i++;
	if (content[i] == '\0')
		return (NULL);
	i++;
	start = i;
	while (i < (int)len && content[i] != '\\')
		i++;
	str = malloc(sizeof(char) * (i - start + 1));
	if (!str)
		return (NULL);
	copy_str_without_slash(str, &(content[start]), i - start + 2);
	return (str);
}

char	*find_words_in_single_quote(char *src, char ch)
{
	char	*dest;
	size_t	i;
	int		j;

	dest = malloc(sizeof(char) * ft_strlen(src));
	if (!dest)
		return (NULL);
	j = 0;
	i = 0;
	while (i < ft_strlen(src))
	{
		if (src[i] == ch)
			i++;
		else
		{
			dest[j] = src[i];
			j++;
			i++;
		}
	}
	dest[j] = '\0';
	return (dest);
}

char	*find_words_in_quote(char *src, char ch)
{
	char	*dest;
	size_t	i;
	size_t	j;
	size_t	len;

	len = ft_strlen(src);
	dest = malloc(sizeof(char) * (len + 1));
	if (!dest)
		return (NULL);
	i = 0;
	j = 0;
	while (i < len)
	{
		if (src[i] == ch)
			i++;
		else if (src[i] == '\\' && (i + 1) < len && src[i + 1] == ch)
		{
			dest[j++] = src[i + 1];
			i += 2;
		}
		else
			dest[j++] = src[i++];
	}
	dest[j] = '\0';
	return (dest);
}
