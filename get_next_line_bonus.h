/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   get_next_line_bonus.h                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: joabasil <joabasil@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2022/10/06 16:16:42 by joabasil          #+#    #+#             */
/*   Updated: 2026/12/04 16:30:24 by joabasil         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef GET_NEXT_LINE_BONUS_H
# define GET_NEXT_LINE_BONUS_H

# include <stdlib.h>
# include <unistd.h>

# ifndef OPEN_MAX
#  define OPEN_MAX 1000
# endif

# ifndef BUFFER_SIZE
#  define BUFFER_SIZE 10
# endif

typedef struct s_fd
{
	char	*rtn_buffer;
	char	read_buffer[BUFFER_SIZE];
	int		rtn_i;
	int		read_i;
	int		red;
	int		to_free;
	int		eof;
}	t_fd;

char	*get_next_line(int fd);
char	*utils(t_fd *the_fd, int fd);
#endif
