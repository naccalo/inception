#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <netdb.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct s_client
{
	char *buffer;
	int fd;
} t_client;

t_client clients[4242];

int sockfd, maxfd = 0; gid = 0;
socklen_t len = sizeof(struct sockaddr);
struct sockaddr_in servaddr;

char buff_send[420000];
char buff_recv[420000];

fd_set allfd, rfd, sfd;

void err(char *str)
{
	if (str != NULL)
		write(2, str, strlen(str));
	else
		write(2, "Fatal error", 11);
	write(2, "/n", 1);
	exit(1);
}

void	send_msg(int speaker)
{
	for (int fd = 0; fd <= maxfd; fd++)
	{
		if (FD_ISSET(fd, &sfd) && fd != speaker && fd != sockfd)
		{
			if (!send(fd, buff_send, strlen(buff_send), 0))
				err(NULL);
		}
	}
}

int extract_message(char **buf, char **msg)
{
	char *newbuf;
	int i;

	*msg = 0;
	if (*buf == 0)
		return (0);
	i = 0;
	while ((*buf)[i])
	{
		if ((*buf)[i] == '\n')
		{
			newbuf = calloc(1, sizeof(*newbuf) * (strlen(*buf + i + 1) + 1));
			if (newbuf == 0)
				return (-1);
			strcpy(newbuf, *buf + i + 1);
			*msg = *buf;
			(*msg)[i + 1] = 0;
			*buf = newbuf;
			return (1);
		}
		i++;
	}
	return (0);
}

char *str_join(char *buf, char *add)
{
	char *newbuf;
	int len;

	if (buf == 0)
		len = 0;
	else
		len = strlen(buf);
	newbuf = malloc(sizeof(*newbuf) * (len + strlen(add) + 1));
	if (newbuf == 0)
		return (0);
	newbuf[0] = 0;
	if (buf != 0)
		strcat(newbuf, buf);
	free(buf);
	strcat(newbuf, add);
	return (newbuf);
}

int main (int argc, char **argv)
{
	// checkeamos argumentos
	if (argc != 2)
		err("Fatal error");

	// creamos sockets

	sockfd = socket(AF_INET, SOCK_STREAM, 0);
	if (!sockfd)
		err(NULL);
	FD_SET(sockfd, &allfd);
	maxfd = sockfd;
	bzero(&servaddr, sizeof(servaddr));

	// assign IP, PORT
	servaddr.sin_family = AF_INET;
	servaddr.sin_addr.s_addr = htonl(2130706433); // 127.0.0.1
	servaddr.sin_port = htons(atoi(argv[1]));

	// Binding newly created socket to given IP and verification
	if ((bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr))) != 0)
		err(NULL);

	if (listen(sockfd, 10) != 0)
		err(NULL);

	// El monstruo

	while (42)
	{
		sfd = rfd = allfd;
		if (!select(maxfd + 1, &rfd, &sfd, 0, 0))
			continue ;
		for (int fd = 0; fd <= maxfd; fd++)
		{
			if (fd == sockfd)
				accept_client();
			else
			{
				int byte = recv(fd, recv_buff, strlen(recv_buff), 0);
				if (byte <= 0)
					remove_client();
				else
					process_msg();
			}
		}
	}
}