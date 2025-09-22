#pragma once
#include <boost/tokenizer.hpp>
#include <boost/xpressive/xpressive.hpp>
#include <boost/lexical_cast.hpp>
   namespace gb28181_north
{


	namespace __detail
	{
		namespace __parse_sip_head
		{
			using namespace boost::xpressive;

			inline bool parse_request_respon_line(const std::string &instr, sip_head &shead)
			{
				static const char* version_or_method = "(?>(SIP/2.0|[A-Z]+))";
				static const char* code_or_uri = "(?>([0-9]{3}|[^ \f\n\r\t\v]+))";
				//static const char* version_or_state = "(?>(SIP/2.0|[ A-Za-z]+))";
				static const char* version_or_state = "(?>(SIP/2.0|[^\f\n\r\t\v]+))";

				sregex* rex;
				sregex s_rex;
				try
				{
					  s_rex = sregex::compile(
						std::string()
						+ version_or_method + " "
						+ code_or_uri + " " + version_or_state
						);

					rex = &s_rex;
				}
				catch (const boost::xpressive::regex_error& e)
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "parse failed %s\n", e.what());
					return false;
				}

				boost::xpressive::smatch what;

				if (boost::xpressive::regex_match(instr, what, *rex))
				{
					std::string	version_or_method = what[1].str();
					std::string code_or_uri = what[2].str();
					std::string statu = what[3].str();
					shead.statu_code = code_or_uri;

					if (version_or_method == "SIP/2.0")
						shead.msg_type = E_msg_sip_respon;
					else if (version_or_method == "MESSAGE")
						shead.msg_type = E_msg_sip_message;
					else if (version_or_method == "INVITE")
						shead.msg_type = E_msg_sip_invite;
					else if (version_or_method == "SUBSCRIBE")
						shead.msg_type = E_msg_sip_subscribe;
					else if(version_or_method == "ACK")
						shead.msg_type = E_msg_sip_ACK;
					else if (version_or_method == "BYE")
						shead.msg_type = E_msg_sip_BYE;
					else if (version_or_method == "INFO")
						shead.msg_type = E_msg_sip_INFO;
					else
					{
						GB28181_DBG_PRINT(DBG_GB28181_ERR, "msgtype=%s unkonw\n", version_or_method.c_str());
						shead.msg_type = E_msg_sip_unkonw;
					}

					return true;
				}

				return false;
			}
			inline bool parse_from_line(const std::string &instr, sip_head &shead)
			{
				static const char* from_regex = "(?>([^\f\n\r\t\v]+))";
				sregex* rex;
				sregex s_rex;
				try
				{
					s_rex = sregex::compile(
						std::string()
						+ "from[ ]*:[ ]*"
						+ from_regex, boost::xpressive::regex_constants::icase
						);

					rex = &s_rex;
				}
				catch (const boost::xpressive::regex_error& e)
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "parse failed %s\n", e.what());
					return false;
				}

				boost::xpressive::smatch what;

				if (regex_match(instr, what, *rex))
				{
					shead.from = what[1].str();
					return true;
				}
				GB28181_DBG_PRINT(DBG_GB28181_INFO, "fromstr not find \n");

				return false;
			}

			inline bool parse_to_line(const std::string &instr, sip_head &shead)
			{
				static const char* from_regex = "(?>([^\f\n\r\t\v]+))";
				sregex* rex;
				sregex s_rex;
				try
				{
					s_rex = sregex::compile(
						std::string()
						+ "to[ ]*:[ ]*"
						+ from_regex, boost::xpressive::regex_constants::icase
						);

					rex = &s_rex;
				}
				catch (const boost::xpressive::regex_error& e)
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "parse failed %s\n", e.what());
					return false;
				}

				boost::xpressive::smatch what;

				if (boost::xpressive::regex_match(instr, what, *rex))
				{
					shead.to = what[1].str();
					return true;
				}
				GB28181_DBG_PRINT(DBG_GB28181_INFO, "fromstr not find \n");

				return false;
			}
			inline bool parse_call_id_line(const std::string &instr, std::string &outstr)
			{
				static const char* call_regex = "(?>([^ <>\f\n\r\t\v]+))";
				sregex* rex;
				sregex s_rex;
				try
				{
					 s_rex = boost::xpressive::sregex::compile(
						std::string()
						+ "Call-ID[ ]*:[ ]*"
						+ call_regex + "[ ]*", boost::xpressive::regex_constants::icase
						);

					rex = &s_rex;
				}
				catch (const boost::xpressive::regex_error& e)
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "parse failed %s\n", e.what());
					return false;
				}

				boost::xpressive::smatch what;

				if (boost::xpressive::regex_match(instr, what, *rex))
				{
					outstr = what[1].str();

					return true;
				}

				return false;
			}
			inline bool parse_cseq_line(const std::string &instr, sip_head &shead)
			{
				static const char* cseq_regex = "(?>([0-9]+))";
				static const char* msg_regex = "(?>([A-Za-z]+))";
				sregex* rex;
				sregex s_rex;
				try
				{
					 s_rex = sregex::compile(
						std::string()
						+ "cseq[ ]*:[ ]*"
						+ cseq_regex + "[ ]*" + msg_regex + "[ ]*", boost::xpressive::regex_constants::icase
						);

					rex = &s_rex;
				}
				catch (const boost::xpressive::regex_error& e)
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "parse failed %s\n", e.what());
					return false;
				}

				boost::xpressive::smatch what;

				if (boost::xpressive::regex_match(instr, what, *rex))
				{
					shead.seq = what[1].str();
					shead.seq_type = what[2].str();
					return true;
				}

				return false;
			}

			inline void parse_date_time(const std::string &instr, std::string &outstr)
			{
				static const char* mete_regex = "(?>([0-9]{4}-[0-9]{2}-[0-9]{2}T[0-9]{2}:[0-9]{2}:[0-9]{2}))";
				sregex* rex;
				sregex s_rex;
				try
				{
					s_rex = sregex::compile(
						std::string() +
						"Date[ ]*:[ ]*" + mete_regex, boost::xpressive::regex_constants::icase
						);

					rex = &s_rex;
				}

				catch (const boost::xpressive::regex_error& e)
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "parse failed %s\n", e.what());
					return;
				}

				boost::xpressive::smatch what;

				if (boost::xpressive::regex_match(instr, what, *rex))
				{
					outstr = what[1].str();

					return;
				}
				return;
			}

			inline bool parse_content_length_line(const std::string &instr, std::string &outstr)
			{
				static const char* ct_regex = "(?>([0-9]+))";
				sregex* rex;
				sregex s_rex;
				try
				{
					 s_rex = sregex::compile(
						std::string()
						+ "Content-Length[ ]*:[ ]*"
						+ ct_regex + "[ ]*", boost::xpressive::regex_constants::icase
						);

					rex = &s_rex;
				}
				catch (const boost::xpressive::regex_error& e)
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "parse failed %s\n", e.what());
					return false;
				}

				boost::xpressive::smatch what;

				if (boost::xpressive::regex_match(instr, what, *rex))
				{
					outstr = what[1].str();

					return true;
				}

				return false;
			}
			inline bool parse_contact_line(const std::string &instr, sip_head &shead)
			{
				static const char* concat_regex = "(?>([^ \f\n\r\t\v]+@[^ >\f\n\r\t\v]+))";
				static const char* m_regex = "([>]{1})";

				sregex* rex;
				sregex s_rex;
				try
				{
					 s_rex = sregex::compile(
						std::string()
						+ "contact[ ]*:[ ]*" + "[^\f\n\r\t\v]*" + "<sip:"
						+ concat_regex + m_regex + "[^\f\n\r\t\v]*", boost::xpressive::regex_constants::icase
						);

					rex = &s_rex;
				}
				catch (const boost::xpressive::regex_error& e)
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "parse failed %s\n", e.what());
					return false;
				}

				boost::xpressive::smatch what;

				if (boost::xpressive::regex_match(instr, what, *rex))
				{
					GB28181_DBG_PRINT(DBG_GB28181_INFO, "contact= %s\n", what[1].str().c_str());
					typedef boost::tokenizer<boost::char_separator<char> > tokenizer;
					boost::char_separator<char> sep("@");
					tokenizer tokens(what[1].str(), sep);
					for (tokenizer::iterator tok_iter = tokens.begin(); tok_iter != tokens.end(); ++tok_iter)
					{

						if (tok_iter == tokens.begin())
							shead.contact_id = *tok_iter;
						else
						{
							if ((*tok_iter).find(':') == std::string::npos)
							{
								shead.contact_host = *tok_iter;
								break;
							}
							boost::char_separator<char> sep2(":");
							tokenizer tok(*tok_iter, sep2);
							for (tokenizer::iterator iter = tok.begin(); iter != tok.end(); ++iter)
							{
								if (iter == tok.begin())
									shead.contact_host = *iter;
								else
									shead.contact_port = *iter;
							}

						}

					}

					return true;
				}
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "parse failed\n");
				return false;
			}


			inline void parse_auth_metedata(const std::string &instr, std::string &outstr)
			{
				static const char* mete_regex = "(?>([^ \f\n\r\t\v\"]+))";
				static const char* m_regex = "([\"]*)";
				sregex* rex;
				sregex s_rex;
				try
				{
					 s_rex = sregex::compile(
						std::string()
						+ "[^\f\n\r\t\v]*" + "=[ ]*[\"]*" + mete_regex + m_regex, boost::xpressive::regex_constants::icase
						);

					rex = &s_rex;
				}

				catch (const boost::xpressive::regex_error& e)
				{
					GB28181_DBG_PRINT(DBG_GB28181_ERR, "parse failed %s\n", e.what());
					return;
				}

				boost::xpressive::smatch what;

				if (boost::xpressive::regex_match(instr, what, *rex))
				{
					outstr = what[1].str();

					return;
				}
				//GB28181_DBG_PRINT(DBG_GB28181_ERR, "ct= %s\n", outstr.c_str());
				return;
			}
			inline int parse_auth_m(const char *instr, std::string &outs)
			{
				const char *fyh = strchr(instr, '"');
				if (fyh == NULL)
					return 0;
				const char *eyh = strrchr(instr, '"');
				if (eyh == NULL)
					return 0;
				if (eyh - fyh - 1 <= 0)
					return 0;
				std::string ot(fyh+1, eyh-fyh-1);
				outs = ot;
				return 1;
			}

			inline int parse_auth_mm(const char *instr, std::string &outs)
			{
				const char *fyh = strchr(instr, '=');
				if (fyh == NULL)
					return 0;
				const char *eyh = strrchr(instr, '\0');
				if (eyh == NULL)
					return 0;
				if (eyh - fyh - 1 <= 0)
					return 0;
				std::string ot(fyh+1, eyh-fyh-1);					
				outs = ot;
				return 1;
			}
			inline void parse_www_auth_line(const std::string &instr, sip_head &shead)
			{

				typedef boost::tokenizer<boost::char_separator<char> > tokenizer;
				boost::char_separator<char> sep(",");
				tokenizer tokens(instr, sep);
				algorithm_info info;
				for (tokenizer::iterator tok_iter = tokens.begin(); tok_iter != tokens.end(); ++tok_iter)
				{
					if (strcasestr((*tok_iter).c_str(), "realm") != NULL)
						if (!parse_auth_m((*tok_iter).c_str(), info.realm))
						{
							GB28181_DBG_PRINT(DBG_GB28181_ERR, "parse auth failed\n");
						}

					if (strcasestr((*tok_iter).c_str(), "nonce") != NULL)
						if (!parse_auth_m((*tok_iter).c_str(), info.nonce))
						{
							GB28181_DBG_PRINT(DBG_GB28181_ERR, "parse auth failed\n");
						}

					if (strcasestr((*tok_iter).c_str(), "opaque") != NULL)
						if (!parse_auth_m((*tok_iter).c_str(), info.opaque))
						{
							GB28181_DBG_PRINT(DBG_GB28181_ERR, "parse auth failed\n");
						}

					if (strcasestr((*tok_iter).c_str(), "algorithm") != NULL)
						if (!parse_auth_mm((*tok_iter).c_str(), info.algorith))
						{
							GB28181_DBG_PRINT(DBG_GB28181_ERR, "parse auth failed\n");
						}
				}
				GB28181_DBG_PRINT(DBG_GB28181_DBG, "----------infioooo\n" );
				shead.ainfo.push_back(info);
			}
		}

		inline bool parse_sip_header(const std::string &head_str, sip_head &shead)
		{		
			typedef boost::tokenizer<boost::char_separator<char> > tokenizer;
			boost::char_separator<char> sep("\r\n");
			tokenizer tokens(head_str, sep);
			for (tokenizer::iterator tok_iter = tokens.begin(); tok_iter != tokens.end(); ++tok_iter)
			{
				if (tok_iter == tokens.begin())
				{
					if (!__parse_sip_head::parse_request_respon_line(*tok_iter, shead))
						return false;
					continue;
				}

				if (shead.via.empty() && strcasestr((*tok_iter).c_str(), "Via") == (*tok_iter).c_str())
				{
					shead.via = *tok_iter;
					continue;
				}
				if (shead.to.empty() && strcasestr((*tok_iter).c_str(), "to") == (*tok_iter).c_str())
				{
					__parse_sip_head::parse_to_line(*tok_iter, shead);
					continue;
				}
				if (shead.subject.empty() && strcasestr((*tok_iter).c_str(), "Subject") == (*tok_iter).c_str())
				{
					shead.subject = *tok_iter;
					continue;
				}
				if (shead.event.empty() && strcasestr((*tok_iter).c_str(), "Event") == (*tok_iter).c_str())
				{
					shead.event = *tok_iter;
					continue;
				}
				if (shead.expires.empty() && strcasestr((*tok_iter).c_str(), "Expires") == (*tok_iter).c_str())
				{
					shead.expires = *tok_iter;
					continue;
				}
				if (shead.from.empty() && strcasestr((*tok_iter).c_str(), "from") == (*tok_iter).c_str())
					__parse_sip_head::parse_from_line(*tok_iter, shead);

				if (shead.call_id.empty() && strcasestr((*tok_iter).c_str(), "call-id") == (*tok_iter).c_str())
					__parse_sip_head::parse_call_id_line(*tok_iter, shead.call_id);

				if (shead.content_length.empty() && strcasestr((*tok_iter).c_str(), "content-length") == (*tok_iter).c_str())
					__parse_sip_head::parse_content_length_line(*tok_iter, shead.content_length);

				if (shead.seq.empty() && strcasestr((*tok_iter).c_str(), "cseq") == (*tok_iter).c_str())
					__parse_sip_head::parse_cseq_line(*tok_iter, shead);

				if (shead.date_time.empty() && strcasestr((*tok_iter).c_str(), "Date") == (*tok_iter).c_str())
					shead.date_time = *tok_iter;
					//__parse_sip_head::parse_date_time(*tok_iter, shead.date_time);

				if (strcasestr((*tok_iter).c_str(), "WWW-Authenticate") == (*tok_iter).c_str())
					__parse_sip_head::parse_www_auth_line(*tok_iter, shead);

				if ((shead.statu_code.find("30") != std::string::npos || shead.statu_code.find("38") != std::string::npos) && shead.statu_code.size()==3 && shead.contact_host.empty())
					__parse_sip_head::parse_contact_line(*tok_iter, shead);
			}
			return true;
		}

		inline int parse_invite_msg(boost::shared_ptr<play_info> plinfo, boost::shared_ptr<std::string> body)
		{
			typedef boost::tokenizer<boost::char_separator<char> > tokenizer;
			boost::char_separator<char> sep("\r\n");
			tokenizer tokens(*body, sep);
			bool sdp_m_flag = false;
			bool sdp_c_flag = false;
			for (tokenizer::iterator tok_iter = tokens.begin(); tok_iter != tokens.end(); ++tok_iter)
			{

				if ((*tok_iter).find("s=") != std::string::npos)
				{
					if ((*tok_iter).find("Playback") != std::string::npos)
						plinfo->play_type = 1;
					else if ((*tok_iter).find("Download") != std::string::npos)
						plinfo->play_type = 3;
					else if((*tok_iter).find("Play") != std::string::npos)
						plinfo->play_type = 0;
					else 
						plinfo->play_type = 0;
					continue;
				}
				if ((*tok_iter).find("m=video") != std::string::npos || (*tok_iter).find("m=audio") != std::string::npos)
				{
					sdp_m_flag = true;
					boost::char_separator<char> ms(" ");
					tokenizer mtok(*tok_iter, ms);
					int i = 0;
					for (tokenizer::iterator it = mtok.begin(); it != mtok.end(); ++it)
					{
						if (i == 1)
						{
							if (!my_lexical_cast(*(it), plinfo->remote_port))
							{
								GB28181_DBG_PRINT(DBG_GB28181_ERR, "the remote_port lexcast error\n");
								return  -1;
							}
							//plinfo->remote_port = boost::lexical_cast<int>(*(it));
						}
						if (i == 2)
						{
							if (*(it) == "TCP/RTP/AVP")
								plinfo->is_udp = false;
							else if(*(it) == "RTP/AVP")
								plinfo->is_udp = true;
							else 
								return -1;
							plinfo->transaction_type = *it;
						}
						if (i > 2)
						{
							//plinfo->vpayload.push_back(boost::lexical_cast<unsigned short>(*it));
							unsigned short tmp = 0;
							if (!my_lexical_cast(*(it), tmp))
							{
								GB28181_DBG_PRINT(DBG_GB28181_ERR, "lexcast error\n");
							}
							else
							{
								plinfo->vpayload.push_back(tmp);
							}
						}
						++i;
					}
					continue;
				}
				if ((*tok_iter).find("y=") != std::string::npos)
				{
					plinfo->ssrc = (*tok_iter).c_str() + 2;
					continue;
				}
				if ((*tok_iter).find("a=setup") != std::string::npos)
				{
					size_t pos = (*tok_iter).find(":");
					if (pos != std::string::npos)
					{
						plinfo->connect_type = (*tok_iter).c_str() + pos + 1;
					}
					continue;
				}
				if ((*tok_iter).find("a=downloadspeed") != std::string::npos)
				{
					size_t pos = (*tok_iter).find(":");
					if (pos != std::string::npos)
					{
						plinfo->download_speed = (*tok_iter).c_str() + pos + 1;
					}
					continue;
				}
				if ((*tok_iter).find("a=streamnumber") != std::string::npos)
				{
					size_t pos = (*tok_iter).find(":");
					if (pos != std::string::npos)
					{	
						plinfo->is_invite_control_streamtype = true;
						std::string streamType = (*tok_iter).c_str() + pos + 1;
						if(streamType.find("0") != std::string::npos)	
							plinfo->stream_type = 0;
						else if(streamType.find("1") != std::string::npos)
							plinfo->stream_type = 1;
						else
							plinfo->is_invite_control_streamtype = false;
					}
					continue;
				}
				
				if ((*tok_iter).find("c=IN") != std::string::npos)
				{
					sdp_c_flag = true;
					boost::char_separator<char> ms(" ");
					tokenizer mtok(*tok_iter, ms);
					int i = 0;
					for (tokenizer::iterator it = mtok.begin(); it != mtok.end(); ++it)
					{
						if (i == 1)
						{
							if (*it == "IP4")
								plinfo->is_ipv4 = true;
							else
								plinfo->is_ipv4 = false;
						}
						if (i == 2)
							plinfo->remote_ip = *it;
						i++;
					}
				}
				if ((*tok_iter).find("t=") != std::string::npos)
				{
					boost::char_separator<char> ms("= ");
					tokenizer mtok(*tok_iter, ms);
					int i = 0;
					for (tokenizer::iterator it = mtok.begin(); it != mtok.end(); ++it)
					{
						if (i == 1)
							my_lexical_cast(*it, plinfo->start_time);
						if (i == 2)
							my_lexical_cast(*it, plinfo->end_time);
						i++;
					}
				}
			}
			if(sdp_m_flag && sdp_c_flag )
				return 0;
			else
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "the m= or c= parse error! %d, %d\n",sdp_m_flag, sdp_c_flag);
				return -1;
			}
		}

		inline bool parse_control_line(const char *regex_no_need, const char* regex_need, const std::string &instr, std::string &out)
		{
			using namespace boost::xpressive;

			sregex* rex;
			sregex s_rex;
			try
			{
				 s_rex = sregex::compile(
					std::string() + regex_no_need 
					+ regex_need, boost::xpressive::regex_constants::icase
					);

				rex = &s_rex;
			}
			catch (const boost::xpressive::regex_error& e)
			{
				GB28181_DBG_PRINT(DBG_GB28181_ERR, "parse failed %s\n", e.what());
				return false;
			}

			boost::xpressive::smatch what;

			if (boost::xpressive::regex_match(instr, what, *rex))
			{
				out = what[1].str();
				return true;
			}
			GB28181_DBG_PRINT(DBG_GB28181_INFO, "fromstr not find \n");

			return false;
		}
		
		inline void parse_info_msg(boost::shared_ptr<play_info> plinfo, boost::shared_ptr<std::string> body)
		{
			typedef boost::tokenizer<boost::char_separator<char> > tokenizer;
			boost::char_separator<char> sep("\r\n");
			tokenizer tokens(*body, sep);
			for (tokenizer::iterator tok_iter = tokens.begin(); tok_iter != tokens.end(); ++tok_iter)
			{
				if ((*tok_iter).find("PAUSE") != std::string::npos)
				{
					plinfo->pc = e_playback_pause;
					continue;
				}
				if ((*tok_iter).find("CSeq") != std::string::npos)
				{
					std::string out;
					parse_control_line("Cseq[ ]*:[ ]*", "(?>([^ \f\n\r\t\v]+))" , *tok_iter, out);
					if (!my_lexical_cast(out, plinfo->info_cseq))
					{
						GB28181_DBG_PRINT(DBG_GB28181_ERR, "lexcast error,s=%s, tstr=%s\n", (*tok_iter).c_str(), out.c_str());
					}					
					continue;
				}
				if ((*tok_iter).find("Scale") != std::string::npos)
				{
					std::string out;
					parse_control_line("Scale[ ]*:[ ]*", "(?>([^ \f\n\r\t\v]+))", *tok_iter, out);
					if (!my_lexical_cast(out, plinfo->scale))
					{
						GB28181_DBG_PRINT(DBG_GB28181_ERR, "lexcast error,out=%s, tok=%s\n",out.c_str(), (*tok_iter).c_str());
						continue;
					}
					if(plinfo->pc == e_playback_seek)
						plinfo->pc = e_playback_seek_scale;
					else
						plinfo->pc = e_playback_scale;
				}
				if ((*tok_iter).find("Range") != std::string::npos)
				{
					boost::char_separator<char> oth(".=-");
					tokenizer toks(*tok_iter, oth);
					
					tokenizer::iterator it = toks.begin();
					++it;
					if (it != toks.end())
					{
						if (*it == "now")
							plinfo->pc = e_playback_play;
						else
						{
							if (!my_lexical_cast((*it).c_str(), plinfo->range))
							{
								GB28181_DBG_PRINT(DBG_GB28181_ERR, "lexcast error\n");
								continue;
							}
							if (plinfo->pc == e_playback_scale)
								plinfo->pc = e_playback_seek_scale;
							else
								plinfo->pc = e_playback_seek;
						}
					}
				}
			}

			GB28181_DBG_PRINT(DBG_GB28181_INFO, "pc=%d,scale=%f\n", plinfo->pc, plinfo->scale);

		}
	}
}
