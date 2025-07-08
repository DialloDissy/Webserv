/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HandlerCgi.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sidiallo <sidiallo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/07/08 20:29:02 by sidiallo          #+#    #+#             */
/*   Updated: 2025/07/08 20:29:03 by sidiallo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HandlerCgi.hpp"

HandlerCgi::HandlerCgi(Request &request, CgiData &data)
            : request_(request), cgi_data_(data)
{
}
