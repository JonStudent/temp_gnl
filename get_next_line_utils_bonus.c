/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   get_next_line_utils_bonus.c                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: joabasil <joabasil@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2022/10/06 20:17:43 by joabasil          #+#    #+#             */
/*   Updated: 2026/12/04 16:29:40 by joabasil         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "get_next_line_bonus.h"

char	*utils(t_fd *file, int fd)
{
	if (!file->red)
	{
		file->read_i = 0;
		file->red = read(fd, file->read_buffer, BUFFER_SIZE);
		if (file->red < BUFFER_SIZE && file->red >= 0)
			file->eof = 1;
	}
	if (!file->rtn_buffer || file->red == -1
		|| (!file->rtn_i && !file->red && file->eof))
	{
		free(file->rtn_buffer);
		return (0);
	}
	if (file->rtn_i && !(file->rtn_i % BUFFER_SIZE)
		&& (!file->to_free || --file->to_free) && ++file->to_free)
		return (get_next_line(fd));
	if (file->red && file->red--)
		file->rtn_buffer[file->rtn_i++] = file->read_buffer[file->read_i++];
	if ((file->red || !file->eof) && file->rtn_buffer[file->rtn_i - 1] != '\n')
		return (utils(file, fd));
	file->rtn_buffer[file->rtn_i] = '\0';
	file->rtn_i = 0;
	return (file->rtn_buffer);
}
