/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   get_next_line_bonus.c                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: joabasil <joabasil@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2022/10/06 16:15:24 by joabasil          #+#    #+#             */
/*   Updated: 2026/12/04 16:29:40 by joabasil         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "get_next_line_bonus.h"

char	*get_next_line(int fd)
{
	static t_fd	tab[OPEN_MAX];
	char		*temp_buffer;
	int			tmp_i;

	if (fd >= OPEN_MAX || fd < 0)
		return (0);
	tmp_i = -1;
	temp_buffer = malloc(tab[fd].rtn_i + BUFFER_SIZE + 1);
	while (temp_buffer && ++tmp_i < tab[fd].rtn_i)
		temp_buffer[tmp_i] = tab[fd].rtn_buffer[tmp_i];
	if (tab[fd].to_free)
		free(tab[fd].rtn_buffer);
	tab[fd].rtn_buffer = temp_buffer;
	return (utils(&tab[fd], fd));
}
