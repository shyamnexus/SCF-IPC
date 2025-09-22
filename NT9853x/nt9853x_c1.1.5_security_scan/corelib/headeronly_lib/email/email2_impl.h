#pragma once

#include <email/email2.h>
#include <hl/net_driver.h>

#include <boost/algorithm/string.hpp>
#include <boost/archive/iterators/base64_from_binary.hpp>
#include <boost/archive/iterators/binary_from_base64.hpp>
#include <boost/archive/iterators/insert_linebreaks.hpp>
#include <boost/archive/iterators/transform_width.hpp>
#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/chrono.hpp>
#include <boost/date_time/posix_time/conversion.hpp>
#include <boost/enable_shared_from_this.hpp>
#include <boost/lexical_cast.hpp>
#include <list>
#include <set>
#include <string>
#include <map>
#ifdef _WIN32
//#pragma comment(lib, "libeay32")
//#pragma comment(lib, "ssleay32")
#include <hl/version_check/openssl_impl.h>
#include <hl/version_check/boost_impl.h>
#endif
namespace email2 {
static volatile bool s_not_accumulate;
static not_accumulate_callback s_callback;
static volatile bool s_persian_calendar; 
static to_persian_calendar_cb s_to_persian_cb;
struct email_tag;
typedef ho::net_service2<email_tag> email_service;

namespace detail {
using std::string;
using std::vector;
struct config {
  bool enable;
  string smtp_server;
  string smtp_port;
  string usr;
  string pwd;
  string sender;
  vector<string> to;
  unsigned int encrypt_type;
  unsigned int min_interval_minitues;
  string subject;
  string content_header;
  bool store_first;
};

static void base64_encode(char *b, const char *p, size_t s,
                          bool line_break = false, bool end_line_break = true) {
  using namespace boost::archive::iterators;
  typedef base64_from_binary<transform_width<const char *, 6, 8> > base64_enc;

  typedef insert_linebreaks<
      base64_from_binary<transform_width<const char *, 6, 8> >, 72>
      base64_enc_line_break;

  if (line_break)
    b = std::copy(base64_enc_line_break(p), base64_enc_line_break(p + s), b);
  else
    b = std::copy(base64_enc(p), base64_enc(p + s), b);
  size_t pad_bytes = (3 - s % 3) % 3;
  if (pad_bytes--) {
    *b++ = '=';
    if (pad_bytes) *b++ = '=';
  }
  if (end_line_break) {
    *b++ = '\r';
    *b++ = '\n';
  }
  *b = '\0';
}

static void base64_encode_rn(char* b, const char* p, size_t s)
{
    base64_encode(b, p, s, false, false);
    std::string p_str(b);
    if (p_str.size() > 72)
    {
        for (unsigned int i = 72; i < p_str.size(); i += 72)
        {
            p_str.insert(i, "\r\n");
        }
    }
    p_str += "\r\n";
    for (auto& iter : p_str)
        *b++ = iter;
    *b = '\0';
}

static const char *split_tag = "====my_split_tag====";
static config s_config;

using std::list;
using std::map;
using std::set;
struct alarm_email_accumulator {
  struct ch_jpg;
  struct item {
    string ch_name;
    string time;
    ch_jpg *jpg;
    item() : jpg(NULL) {}
  };
  struct ch_jpg {
    string name;
    void *data;
    unsigned int size;
    item *it;
    ch_jpg(const char *n, const void *d, unsigned int s, item *i) {
      name = n;
      data = malloc(s);
      memcpy(data, d, s);
      size = s;
      it = i;
      it->jpg = this;
    }
    ~ch_jpg() {
      free(data);
      it->jpg = NULL;
      it = NULL;
    }
  };
  struct type_group {
    string type;
    unsigned int priority;
    list<item> items;
  };

  struct type_group_compare
      : public std::binary_function<type_group *, type_group *, bool> {
    bool operator()(type_group *a, type_group *b) const {
      return a->priority < b->priority;
    }
  };

  set<type_group *, type_group_compare> tgs;
  map<string, ch_jpg *> jpgs;

  string _content_header;

  // not accumulate
  string _alarm_type;
  string _ch_name;
  string _time;
  string _jpg_name;
  void *_jpg_data;
  unsigned _jpg_data_size;

  alarm_email_accumulator(const string &content_header)
      : _content_header(content_header),
        _jpg_data_size(0),
        _item_i(0),
        _jpg_i(0),
        _jpg_enc_size(0) {
    _it_tg = tgs.end();
    _it_i_init = false;
    _jpg_enc = NULL;
    _acc_buf[0] = '\0';
    _has_item = true;
    _jpg_data = NULL;
  }
  ~alarm_email_accumulator() {
    for (map<string, ch_jpg *>::iterator it = jpgs.begin(); it != jpgs.end();
         ++it)
      delete it->second;
    for (set<type_group *, type_group_compare>::iterator it = tgs.begin();
         it != tgs.end(); ++it)
      delete (*it);
    if (_jpg_enc) free(_jpg_enc);
    if (_jpg_data) free(_jpg_data);
  }

  void accumulate(const alarm_email_parm *parm) {
    if (s_not_accumulate) {
      _alarm_type = parm->alarm_type;
      if (parm->ch_name) _ch_name = parm->ch_name;
      _time = parm->time;
      if (parm->jpg_data) {
        _jpg_name = parm->jpg_name;
        _jpg_data_size = parm->jpg_data_size;
        _jpg_data = (char *)realloc(_jpg_data, _jpg_data_size);
        memcpy(_jpg_data, parm->jpg_data, _jpg_data_size);
      } else {
        _jpg_name.clear();
      }
      return;
    }
    type_group tmp_g;
    tmp_g.priority = parm->alarm_type_priority;
    set<type_group *, type_group_compare>::iterator it_g = tgs.find(&tmp_g);
    type_group *g;
    if (it_g == tgs.end()) {
      g = *(tgs.insert(new type_group(tmp_g)).first);
      g->type = parm->alarm_type;
      g->priority = parm->alarm_type_priority;
    } else
      g = *it_g;

    if (g->items.size() >= 1000) return;
    g->items.push_front(item());
    item *p = &g->items.front();
    if (parm->ch_name != NULL) p->ch_name = parm->ch_name;
    p->time = parm->time;
    if (parm->jpg_data != NULL) {
      if (s_config.store_first) {
        map<string, ch_jpg *>::iterator it = jpgs.find(parm->ch_name);
        if (it != jpgs.end()) {
        } else {
          ch_jpg *jpg = new ch_jpg(parm->jpg_name, parm->jpg_data,
                                   parm->jpg_data_size, p);
          jpgs.insert(std::make_pair(parm->ch_name, jpg));
        }
      } else {
        ch_jpg *jpg =
            new ch_jpg(parm->jpg_name, parm->jpg_data, parm->jpg_data_size, p);
        map<string, ch_jpg *>::iterator it = jpgs.find(parm->ch_name);
        if (it != jpgs.end()) {
          delete it->second;
          it->second = jpg;
        } else {
          jpgs.insert(std::make_pair(parm->ch_name, jpg));
        }
      }
    }
  }

  set<type_group *, type_group_compare>::iterator _it_tg;
  list<item>::iterator _it_i;
  int _item_i;
  bool _it_i_init;
  vector<ch_jpg *> _attachement_jpgs;
  size_t _jpg_i;
  char *_jpg_enc;
  size_t _jpg_enc_size;
  char _acc_buf[512];
  bool _has_item;

  bool get_item_internal(char *buf) {
    if (!_has_item) return false;
    if (_it_i_init) {
      if (_it_i->ch_name.empty()) {
        sprintf(buf, "%d. %s\n", _item_i, _it_i->time.c_str());
      } else {
        if (_it_i->jpg != NULL) {
          _attachement_jpgs.push_back(_it_i->jpg);
          sprintf(buf, "%d. %s %s\n    %s\n", _item_i, _it_i->ch_name.c_str(),
                  _it_i->time.c_str(), _it_i->jpg->name.c_str());
        } else {
          sprintf(buf, "%d. %s %s\n", _item_i, _it_i->ch_name.c_str(),
                  _it_i->time.c_str());
        }
      }

      if (++_it_i == (*_it_tg)->items.end()) _it_i_init = false;
      ++_item_i;
      return true;
    }

    if (_it_tg == tgs.end()) {
      _it_tg = tgs.begin();
      if (!_content_header.empty())
        buf += sprintf(buf, "\n%s\n", _content_header.c_str());
    } else if (++_it_tg == tgs.end()) {
      _jpg_i = 0;
      _has_item = false;
      return false;
    }

    sprintf(buf, "\n%s:\n", (*_it_tg)->type.c_str());
    _it_i = (*_it_tg)->items.begin();
    _item_i = 1;
    _it_i_init = true;
    return true;
  }

  bool get_item(char *buf) {
    bool has_item;
    static const size_t c_size = 54 * 4;
    size_t acc_buf_len = strlen(_acc_buf);
    do {
      has_item = get_item_internal(_acc_buf + acc_buf_len);
      acc_buf_len = strlen(_acc_buf);
    } while (acc_buf_len < c_size && has_item);
    if (acc_buf_len == 0) return false;
    if (acc_buf_len > c_size) {
      base64_encode_rn(buf, _acc_buf, c_size);
      memmove(_acc_buf, _acc_buf + c_size, acc_buf_len - c_size + 1);
    } else {
      base64_encode_rn(buf, _acc_buf, acc_buf_len);
      _acc_buf[0] = '\0';
    }
    return true;
  }

  char *get_jpg() {
    if (s_not_accumulate) {
      if (_jpg_name.empty()) return NULL;

      size_t raw_size = _jpg_data_size;
      size_t jpg_size = (raw_size / 3) * 4 + (raw_size / 54) * 2 + 2048;
      if (_jpg_enc == NULL || _jpg_enc_size < jpg_size) {
        _jpg_enc = (char *)realloc(_jpg_enc, jpg_size);
        _jpg_enc_size = jpg_size;
      }

      char tmp_buf[1024];
      base64_encode(tmp_buf, _jpg_name.c_str(), _jpg_name.size(), false, false);
      sprintf(_jpg_enc,
              "\r\n"
              "--%s\r\n"
              "Content-Type: image/jpg; name=\"=?utf-8?b?%s?=\"\r\n"
              "Content-Transfer-Encoding: base64\r\n"
              "\r\n",
              split_tag, tmp_buf);
      base64_encode_rn(_jpg_enc + strlen(_jpg_enc), (const char *)_jpg_data,
                    _jpg_data_size);

      _jpg_name.clear();
      return _jpg_enc;
    }

    if (_jpg_i >= _attachement_jpgs.size()) return NULL;

    ch_jpg *p_jpg = _attachement_jpgs[_jpg_i];
    size_t raw_size = p_jpg->size;
    size_t jpg_size = (raw_size / 3) * 4 + (raw_size / 54) * 2 + 2048;
    if (_jpg_enc == NULL || _jpg_enc_size < jpg_size) {
      _jpg_enc = (char *)realloc(_jpg_enc, jpg_size);
      _jpg_enc_size = jpg_size;
    }

    char tmp_buf[1024];
    base64_encode(tmp_buf, p_jpg->name.c_str(), p_jpg->name.size(), false,
                  false);
    sprintf(_jpg_enc,
            "\r\n"
            "--%s\r\n"
            "Content-Type: image/jpg; name=\"=?utf-8?b?%s?=\"\r\n"
            "Content-Transfer-Encoding: base64\r\n"
            "\r\n",
            split_tag, tmp_buf);
    base64_encode_rn(_jpg_enc + strlen(_jpg_enc), (const char *)p_jpg->data,
                  p_jpg->size);

    ++_jpg_i;
    return _jpg_enc;
  }
};

static ho::mutex s_mutex;
static alarm_email_accumulator *s_alarm_email_accumulator = NULL;

static void alarm_email_accumulate(const alarm_email_parm *parm) {
  ho::lock_guard lock(s_mutex);
  if (!s_config.enable) return;
  if (s_alarm_email_accumulator == NULL)
    s_alarm_email_accumulator = 
        new alarm_email_accumulator(s_config.content_header);
  s_alarm_email_accumulator->accumulate(parm);
}

typedef boost::asio::steady_timer timer_type;
struct smtp : boost::enable_shared_from_this<smtp> {
  typedef boost::asio::ip::tcp::resolver resolver_type;
  typedef boost::asio::ssl::context context_type;
  typedef boost::asio::ssl::stream<boost::asio::ip::tcp::socket> socket_type;
  char* _file_enc;
  bool _test_flag;
  test_attachement* _ta;
  alarm_email_accumulator *_acc;
  config _config;
  timer_type _timer;
  resolver_type _resolver;
  context_type _context;
  socket_type _socket;
  bool _encrypted;
  bool _starttls;
  boost::asio::streambuf _recv_buf;
  char _send_buf[4096];
  bool _dead;
  vector<string> _rsp_lines;
  size_t _to_index;
  size_t _to_ok_count;
  enum _smtp_e {
    _smtp_ok,
    _smtp_resolve,
    _smtp_connect,
    _smtp_ssl_handshake,
    _smtp_greeting,
    _smtp_ehlo,
    _smtp_starttls,
    _smtp_auth,
    _smtp_usr,
    _smtp_pwd,
    _smtp_mail,
    _smtp_rcpt,
    _smtp_data,
    _smtp_data_content,
    _smtp_data_attachment,
    _smtp_data_end
  };
  enum _smtp_e _state;

  string _et_content;
  email_test_callback _et_callback;
  void *_et_callback_parm;
  int _et_content_type;

  int get_content_type(const std::string& file_name)
  {
      if (file_name.find(".jpg") != std::string::npos)
          return 0;
      else if (file_name.find(".jpeg") != std::string::npos)
          return 1;
      else if (file_name.find(".txt") != std::string::npos)
          return 2;
      else if (file_name.find(".xml") != std::string::npos)
          return 3;
      else if (file_name.find(".gif") != std::string::npos)
          return 4;
      else if (file_name.find(".html") != std::string::npos)
          return 5;
      else if (file_name.find(".png") != std::string::npos)
          return 6;
      else if (file_name.find(".xls") != std::string::npos)
          return 7;
      else if (file_name.find(".csv") != std::string::npos)
          return 8;
      else
          return -1;
  }

  smtp(const config &c, alarm_email_accumulator *acc,
       const email_test_param *etp = NULL, test_attachement* ta = NULL)
      : _file_enc(NULL),
        _test_flag(false),
        _ta(ta),
        _acc(acc),
        _config(c),
        _timer(email_service::get_io_service()),
        _resolver(email_service::get_io_service()),
        _context(boost::asio::ssl::context::sslv23),
        _socket(email_service::get_io_service(), _context),
        _encrypted(false),
        _starttls(false),
        _recv_buf(1024),
        _dead(false),
        _to_index(0),
        _to_ok_count(0),
        _state(_smtp_data_end) {
    if (etp) {
      _et_content = etp->content;
      _et_callback = etp->callback;
      _et_callback_parm = etp->callback_parm;
      _et_content_type = etp->content_type;
    }
    else
    {
        _et_callback_parm = NULL;
        _et_content_type = 0;
        _et_callback = NULL;
    }
  }

  ~smtp() {
    if (_acc != NULL) delete _acc;
    _et_callback = NULL;
    _et_callback_parm = NULL;
    if (_file_enc != NULL) free(_file_enc);
    if (_ta != NULL) delete _ta;
  }

  void set_state(enum _smtp_e s) {
    printf("smtp [%d] set_state\n", (int)s);
    _state = s;
    int mins = 5;
    if (_state == _smtp_data_end) mins = 10;
    start_timeout(mins);
  }

  void start_timeout(int mins) {
#ifdef _WIN32
      _timer.expires_from_now(boost::chrono::seconds(mins * 60));
#else
      _timer.expires_from_now(std::chrono::seconds(mins * 60));
#endif
    _timer.async_wait(std::bind(&smtp::on_timeout, shared_from_this()));
  }

  void on_timeout() {
#ifdef _WIN32
    if (_timer.expires_from_now() <= boost::chrono::seconds(0))
      on_close("timeout");
#else
    if (_timer.expires_from_now() <= std::chrono::seconds(0))
      on_close("timeout");
#endif
  }

  char* get_test_attachement(const std::string& file_name, const char* file_data, unsigned int file_data_size)
  {
      if (file_name.empty())
          return NULL;
      size_t raw_size = file_data_size;
      size_t file_size = (raw_size / 3) * 4 + (raw_size / 54) * 2 + 2048;
      _file_enc = (char*)malloc(file_size * sizeof(char));
      char tmp_buf[1024];
      base64_encode(tmp_buf, file_name.c_str(), file_name.size(), false, false);
      int ret = get_content_type(file_name);
      std::string cont_type;
      switch (ret)
      {
      case 0:
          cont_type = "image/jpg";
          break;
      case 1:
          cont_type = "image/jpeg";
          break;
      case 2:
          cont_type = "plain/text";
          break;
      case 3:
          cont_type = "text/xml";
          break;
      case 4:
          cont_type = "image/gif";
          break;
      case 5:
          cont_type = "text/html";
          break;
      case 6:
          cont_type = "image/png";
          break;
      case 7:
          cont_type = "application/vnd.ms-excel";
          break;
      case 8:
          cont_type = "text/csv";
          break;
      default:
          cont_type = "multipart/mixed";
          break;
      }
      sprintf(_file_enc,
          "\r\n"
          "--%s\r\n"
          "Content-Type: %s; name=\"=?utf-8?b?%s?=\"\r\n"
          "Content-Transfer-Encoding: base64\r\n"
          "\r\n",
          split_tag, cont_type.c_str(), tmp_buf);
      base64_encode_rn(_file_enc + strlen(_file_enc), (const char*)file_data,
          file_data_size);

      return _file_enc;
  }

  void resolve() {
    set_state(_smtp_resolve);
    _resolver.async_resolve(
        boost::asio::ip::tcp::resolver::query(_config.smtp_server,
                                              _config.smtp_port),
        std::bind(&smtp::on_resolve, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
  }

  void on_resolve(const boost::system::error_code &e,
                  boost::asio::ip::tcp::resolver::iterator it) {
    if (_dead) return;
    if (e) {
      on_close(e.message());
      return;
    }

    set_state(_smtp_connect);
    boost::asio::async_connect(
        _socket.lowest_layer(), it,
        std::bind(&smtp::on_connect, shared_from_this(), std::placeholders::_1));
  }

  void on_connect(const boost::system::error_code &e) {
    if (_dead) return;
    if (e) {
      on_close(e.message());
      return;
    }

    if (_config.encrypt_type == 1 ||
        (_config.encrypt_type == 3 && _config.smtp_port == "465"))
      start_ssl_handshake();
    else
      recv_greeting();
  }

  void start_ssl_handshake() {
    set_state(_smtp_ssl_handshake);
    _socket.async_handshake(
        boost::asio::ssl::stream_base::client,
        std::bind(&smtp::on_handshake, shared_from_this(), std::placeholders::_1));
  }

  void on_handshake(const boost::system::error_code &e) {
    if (_dead) return;
    if (e) {
      on_close(e.message());
      return;
    }

    _encrypted = true;
    if (_starttls) {
      auth();
    } else
      recv_greeting();
  }

  void recv_greeting() {
    set_state(_smtp_greeting);
    recv_line();
  }

  void recv_line() {
    if (_encrypted)
      boost::asio::async_read_until(
          _socket, _recv_buf, "\r\n",
          std::bind(&smtp::on_read_line, shared_from_this(), std::placeholders::_1));
    else
      boost::asio::async_read_until(
          _socket.next_layer(), _recv_buf, "\r\n",
          std::bind(&smtp::on_read_line, shared_from_this(), std::placeholders::_1));
  }

  void on_read_line(const boost::system::error_code &e) {
    if (_dead) return;
    if (e) {
      on_close(e.message());
      return;
    }

    std::istream is(&_recv_buf);
    _rsp_lines.resize(_rsp_lines.size() + 1);
    string &line = _rsp_lines.back();
    std::getline(is, line);
    if (line[3] == '-') {
      recv_line();
      return;
    }
    int code = 0;
    try {
      code = boost::lexical_cast<int>(line.c_str(), 3);
    } catch (...) {
    }
    switch (_state) {
      case _smtp_greeting:
        on_smtp_greeting(code);
        break;
      case _smtp_ehlo:
        on_smtp_ehlo(code);
        break;
      case _smtp_starttls:
        on_smtp_starttls(code);
        break;
      case _smtp_auth:
        on_smtp_auth(code);
        break;
      case _smtp_usr:
        on_smtp_usr(code);
        break;
      case _smtp_pwd:
        on_smtp_pwd(code);
        break;
      case _smtp_mail:
        on_smtp_mail(code);
        break;
      case _smtp_rcpt:
        on_smtp_rcpt(code);
        break;
      case _smtp_data:
        on_smtp_data(code);
        break;
      case _smtp_data_end:
        on_smtp_data_end(code);
        break;
      case _smtp_ok:
      case _smtp_resolve:
      case _smtp_connect:
      case _smtp_ssl_handshake:
      case _smtp_data_content:
      case _smtp_data_attachment:
      default:
        on_close("smtp state error\n");
        break;
    }

    _rsp_lines.clear();
  }

  void on_smtp_greeting(int code) {
    if (code != 220) {
      on_close(_rsp_lines.back());
      return;
    }
    set_state(_smtp_ehlo);
    strcpy(_send_buf, "EHLO LOCALHOST\r\n");
    send_data();
  }

  void on_smtp_ehlo(int code) {
    if (code != 250) {
      on_close(_rsp_lines.back());
      return;
    }
    if (!_encrypted && _config.encrypt_type > 1) {
      for (size_t i = 0; i < _rsp_lines.size(); ++i) {
        boost::to_upper(_rsp_lines[i]);
        if (_rsp_lines[i].find("STARTTLS") != std::string::npos) {
          set_state(_smtp_starttls);
          strcpy(_send_buf, "STARTTLS\r\n");
          send_data();
          return;
        }
      }
    }

    auth();
  }

  void auth() {
    if (_config.pwd.empty()) {
      on_smtp_pwd(235);
      return;
    }
    set_state(_smtp_auth);
    strcpy(_send_buf, "AUTH LOGIN\r\n");
    send_data();
  }

  void on_smtp_starttls(int code) {
    if (code != 220) {
      on_close(_rsp_lines.back());
      return;
    }
    _starttls = true;
    start_ssl_handshake();
  }

  void on_smtp_auth(int code) {
    if (code != 334) {
      if (code == 503) {
        on_smtp_greeting(220);
        return;
      }
      on_close(_rsp_lines.back());
      return;
    }
    set_state(_smtp_usr);
    base64_encode(_send_buf, _config.usr.c_str(), _config.usr.size());
    send_data();
  }

  void on_smtp_usr(int code) {
    if (code != 334) {
      on_close(_rsp_lines.back());
      return;
    }
    set_state(_smtp_pwd);
    base64_encode(_send_buf, _config.pwd.c_str(), _config.pwd.size());
    send_data();
  }

  void on_smtp_pwd(int code) {
    if (code != 235) {
      on_close(_rsp_lines.back());
      return;
    }
    set_state(_smtp_mail);
    string mailsender;
    char sender[256] = {0};
    if (_config.sender.find('<', 0) != string::npos &&
        _config.sender.find('>', 0) != string::npos &&
        _config.sender.find('@', 0) != string::npos) {
      if (sscanf(_config.sender.c_str(), "%*[^<]<%[^>]", sender) == 1 &&
          strchr(sender, '@') != NULL) {
        mailsender = sender;
      } else {
        mailsender = _config.usr;
      }
    }
	#ifdef _SENDER_SPECIAL 
	else if (_config.sender.find('@', 0) != string::npos) {
      mailsender = _config.sender;
    } 
	#endif
	else {
      mailsender = _config.usr;
    }

    sprintf(_send_buf, "MAIL FROM:<%s>\r\n", mailsender.c_str());
    send_data();
  }

  void on_smtp_mail(int code) {
    if (code != 250) {
      on_close(_rsp_lines.back());
      return;
    }
    on_smtp_rcpt(250);
  }

  void on_smtp_rcpt(int code) {
    if (_state == _smtp_rcpt && code == 250) _to_ok_count++;
    if (_to_index < _config.to.size()) {
      set_state(_smtp_rcpt);
      sprintf(_send_buf, "RCPT TO:<%s>\r\n", _config.to[_to_index++].c_str());

      send_data();
      return;
    }

    if (_to_ok_count == 0) {
      on_close(_rsp_lines.back());
      return;
    }

    set_state(_smtp_data);
    strcpy(_send_buf, "DATA\r\n");
    send_data();
  }

  void on_smtp_data(int code) {
    if (code != 354) {
      on_close(_rsp_lines.back());
      return;
    }

    tm tm_now =
        boost::posix_time::to_tm(boost::posix_time::second_clock::local_time());
    int year = tm_now.tm_year + 1900;
    int month = tm_now.tm_mon + 1;
    int day = tm_now.tm_mday;
	if (s_persian_calendar && s_to_persian_cb)
		s_to_persian_cb(year, month, day);
    char tm_buf[2048];
    sprintf(tm_buf, " %4d/%02d/%02d %02d:%02d:%02d", year, month, day,
            tm_now.tm_hour, tm_now.tm_min, tm_now.tm_sec);
    _config.subject += tm_buf;
    base64_encode(tm_buf, _config.subject.c_str(), _config.subject.size(),
                  false, false);

    char to_buf[1024];
    int to_buf_n = 0;
    for (size_t i = 0; i < _config.to.size(); ++i) {
      if (i) to_buf[to_buf_n++] = ',';
      to_buf_n += sprintf(to_buf + to_buf_n, "<%s>", _config.to[i].c_str());
    }
    string mailsender;
    char sender[256] = {0};

    if (_config.sender.find('<', 0) != string::npos &&
        _config.sender.find('>', 0) != string::npos &&
        _config.sender.find('@', 0) != string::npos) {
      if (sscanf(_config.sender.c_str(), "%*[^<]<%[^>]", sender) == 1 &&
          strchr(sender, '@') != NULL)
        mailsender = _config.sender;
      else
        mailsender = "<" + _config.usr + ">";
    } 
	#ifdef _SENDER_SPECIAL 
	else if (_config.sender.find('@', 0) != string::npos)
      mailsender = "<" + _config.sender + ">";
	#endif
    else {
      mailsender = _config.sender + "<" + _config.usr + ">";
    }

    if (_acc == NULL) {
      if(_ta)
          set_state(_smtp_data_content);
      else
          set_state(_smtp_data_end);
      sprintf(_send_buf,
              "Subject: =?utf-8?b?%s?=\r\n"
              "Mime-Version: 1.0\r\n"
              "From: %s\r\n"
              "To: %s\r\n"
              "Content-Type: multipart/mixed;boundary=\"%s\"\r\n"
              "\r\n"
              "--%s\r\n"
              "Content-Type: text/%s;charset=utf-8\r\n"
              "Content-Transfer-Encoding: base64\r\n"
              "\r\n",
              tm_buf, mailsender.c_str(), to_buf, split_tag, split_tag,
              (_et_content_type == e_html_format) ? "html" : "plain");
      if (!_config.content_header.empty())
        _et_content = "\n" + _config.content_header + "\n\n" + _et_content;
      base64_encode_rn(tm_buf, _et_content.c_str(), _et_content.size());
      strcat(_send_buf, tm_buf);
      if (!_ta)
      {
        strcat(_send_buf, "\r\n--");
        strcat(_send_buf, split_tag);
        strcat(_send_buf, "--\r\n.\r\n");
      }
    } else if (s_not_accumulate) {
      set_state(_smtp_data_content);
      char subject_buf[256];
      char content_buf[2048];
      s_callback(_acc->_alarm_type.c_str(), _acc->_ch_name.c_str(),
                 _acc->_time.c_str(), _acc->_jpg_name.c_str(), subject_buf,
                 sizeof(subject_buf), content_buf, sizeof(content_buf));
      base64_encode(tm_buf, subject_buf, strlen(subject_buf), false, false);
      sprintf(_send_buf,
              "Subject: =?utf-8?b?%s?=\r\n"
              "Mime-Version: 1.0\r\n"
              "From: %s\r\n"
              "To: %s\r\n"
              "Content-Type: multipart/mixed;boundary=\"%s\"\r\n"
              "\r\n"
              "--%s\r\n"
              "Content-Type: text/plain;charset=utf-8\r\n"
              "Content-Transfer-Encoding: base64\r\n"
              "\r\n",
              tm_buf, mailsender.c_str(), to_buf, split_tag, split_tag);
      base64_encode_rn(tm_buf, content_buf, strlen(content_buf));
      strcat(_send_buf, tm_buf);
    } else {
      set_state(_smtp_data_content);
      sprintf(_send_buf,
              "Subject: =?utf-8?b?%s?=\r\n"
              "Mime-Version: 1.0\r\n"
              "From: %s\r\n"
              "To: %s\r\n"
              "Content-Type: multipart/mixed;boundary=\"%s\"\r\n"
              "\r\n"
              "--%s\r\n"
              "Content-Type: text/plain;charset=utf-8\r\n"
              "Content-Transfer-Encoding: base64\r\n"
              "\r\n",
              tm_buf, mailsender.c_str(), to_buf, split_tag, split_tag);
    }

    send_data();
  }

  void send_data_content() {
    if (!_ta && !s_not_accumulate && _acc->get_item(_send_buf)) {
      send_data();
      return;
    }

    send_attachement();
  }

  void send_attachement() {
    set_state(_smtp_data_attachment);
    char *b;
    if (_ta)
        b = get_test_attachement(_ta->file_name, _ta->file_data.c_str(), _ta->file_data_size);
    else
        b = _acc->get_jpg();
    if (b != NULL && _test_flag == false) {
      if (_ta)
      {
        _test_flag = true;
      }
      send_data(b);
      return;
    }

    set_state(_smtp_data_end);
    sprintf(_send_buf, "\r\n--%s--\r\n.\r\n", split_tag);
    send_data();
  }

  void on_smtp_data_end(int code) {
    if (code != 250) {
      on_close(_rsp_lines.back());
      return;
    }
    _state = _smtp_ok;
    on_close("ok");
  }

  void send_data(char *buf = NULL) {
    if (buf == NULL) buf = _send_buf;
    boost::asio::const_buffers_1 b(boost::asio::buffer(buf, strlen(buf)));
    if (_encrypted)
      boost::asio::async_write(
          _socket, b, std::bind(&smtp::on_write, shared_from_this(), std::placeholders::_1));
    else
      boost::asio::async_write(
          _socket.next_layer(), b,
          std::bind(&smtp::on_write, shared_from_this(), std::placeholders::_1));
  }

  void on_write(const boost::system::error_code &e) {
    if (_dead) return;
    if (e) {
      on_close(e.message());
      return;
    }

    if (_state == _smtp_data_content)
      send_data_content();
    else if (_state == _smtp_data_attachment)
      send_attachement();
    else
      recv_line();
  }

  void close();
  void on_close(const string &what);

  void invoke_email_test_callback() {
    if (_et_callback) {
      ho::lock_guard lock(s_mutex);
      _et_callback((int)_state, _et_callback_parm);
      _et_callback = NULL;
    }
  }
};

template <typename Handler, typename T>
struct _safe_handler
{
    boost::weak_ptr<T> weak_ptr;

    _safe_handler(const Handler& handler, const boost::shared_ptr<T>& shared_ptr)
        : weak_ptr(shared_ptr), _handler(handler) {}

    template <typename A1>
    void operator()(A1& a1)
    {
        _handler(a1);
    }

    template <typename A1, typename A2>
    void operator()(A1& a1, A2& a2)
    {
        _handler(a1, a2);
    }

private:
    Handler _handler;
};

template <typename Handler, typename T>
_safe_handler<Handler, T> safe_handler(const Handler& handler, const boost::shared_ptr<T>& shared_ptr)
{
    return _safe_handler<Handler, T>(handler, shared_ptr);
}

static boost::shared_ptr<timer_type> s_timer;
static boost::shared_ptr<smtp> s_smtp;

void smtp::on_close(const string &what) {
  if (!_dead) {
    printf("smtp [%d] %s\n", (int)_state, what.c_str());
    invoke_email_test_callback();
  }
  close();
}

static void start_interval();
auto s_tick = std::make_shared<size_t>(0);
 
static void on_interval(size_t tick) {
	{
		ho::lock_guard lock(s_mutex);

		if (*s_tick != tick)
			return;
	}
	
  if (s_alarm_email_accumulator) {
    {
      ho::lock_guard lock(s_mutex);

      s_smtp.reset(new smtp(s_config, s_alarm_email_accumulator));
      s_alarm_email_accumulator = NULL;
    }
    s_smtp->resolve();
  } else
  {
    start_interval();
  }
}

static void start_interval() {
  ho::lock_guard lock(s_mutex);
  s_timer = boost::shared_ptr<timer_type>(
      new timer_type(email_service::get_io_service()));
#ifdef __EMAIL2_TEST__
  s_timer->expires_from_now(std::chrono::seconds(3));
#else
#ifdef _WIN32
  s_timer->expires_from_now(
      boost::chrono::seconds(s_config.min_interval_minitues * 60));
#else
  s_timer->expires_from_now(
      std::chrono::seconds(s_config.min_interval_minitues * 60));
#endif
#endif
  s_timer->async_wait(safe_handler(std::bind(&on_interval, ++*s_tick), s_timer));
}

void smtp::close() {
  _dead = true;
  _resolver.cancel();
  _socket.lowest_layer().close();
  _timer.cancel();
  if (s_smtp.get() == this) {
    s_smtp.reset();
    start_interval();
  }
}

void* email_test_start(const email_test_param* p) {
    config c;
    c.enable = (p->c->enable != 0);
    c.smtp_server = p->c->smtp_server;
    c.smtp_port = boost::lexical_cast<string>(p->c->smtp_port);
    c.usr = p->c->usr;
    c.pwd = p->c->pwd;
    if (p->c->sender) c.sender = p->c->sender;
    c.to.clear();
    for (unsigned int i = 0; i < p->c->to_size; ++i) {
        string str = p->c->to[i];
        boost::trim(str);
        if (!str.empty()) c.to.push_back(str);
    }
    c.encrypt_type = p->c->encrypt_type;
    c.min_interval_minitues = p->c->min_interval_minitues;
    if (c.min_interval_minitues == 0) c.min_interval_minitues = 1;
    c.subject = p->c->subject;
    if (p->c->content_header)
        c.content_header = p->c->content_header;
    BOOST_ASSERT(p->content_type == e_text_format ||
        p->content_type == e_html_format);

    boost::shared_ptr<smtp>* s =
        new boost::shared_ptr<smtp>(new smtp(c, NULL, p, NULL));
    (*s)->resolve();
    
    return s;
}

void* email_test_atcm_start(const email_test_param* p, test_attachement* ta) {
    config c;
    c.enable = (p->c->enable != 0);
    c.smtp_server = p->c->smtp_server;
    c.smtp_port = boost::lexical_cast<string>(p->c->smtp_port);
    c.usr = p->c->usr;
    c.pwd = p->c->pwd;
    if (p->c->sender) c.sender = p->c->sender;
    c.to.clear();
    for (unsigned int i = 0; i < p->c->to_size; ++i) {
        string str = p->c->to[i];
        boost::trim(str);
        if (!str.empty()) c.to.push_back(str);
    }
    c.encrypt_type = p->c->encrypt_type;
    c.min_interval_minitues = p->c->min_interval_minitues;
    if (c.min_interval_minitues == 0) c.min_interval_minitues = 1;
    c.subject = p->c->subject;
    if (p->c->content_header)
        c.content_header = p->c->content_header;
    BOOST_ASSERT(p->content_type == e_text_format ||
        p->content_type == e_html_format);

    test_attachement* pta = new test_attachement(*ta);

    boost::shared_ptr<smtp>* s =
        new boost::shared_ptr<smtp>(new smtp(c, NULL, p, pta));
    (*s)->resolve();

    return s;
}

void email_test_stop(void **et) {
  if (et == NULL || *et == NULL) return;

  boost::shared_ptr<smtp> *s = (boost::shared_ptr<smtp> *)(*et);
  bool need_stop = false;
  {
    ho::lock_guard lock(s_mutex);
    if ((*s)->_et_callback) {
      need_stop = true;
      (*s)->_et_callback = NULL;
    }
  }
  if (need_stop) {
    email_service::get_io_service().dispatch(std::bind(&smtp::close, *s));
  }

  delete s;
  *et = NULL;
}

static void on_set_config() {
  if (s_smtp) s_smtp->close();

  start_interval();
}

static void set_config(const alarm_email_config *parm) {
  ho::lock_guard lock(s_mutex);

  s_config.enable = (parm->enable != 0);
  s_config.smtp_server = parm->smtp_server;
  s_config.smtp_port = boost::lexical_cast<string>(parm->smtp_port);
  s_config.usr = parm->usr;
  s_config.pwd = parm->pwd;
  if (parm->sender) s_config.sender = parm->sender;
  s_config.to.clear();
  for (unsigned int i = 0; i < parm->to_size; ++i) {
    string str = parm->to[i];
    boost::trim(str);
    if (!str.empty()) s_config.to.push_back(str);
  }
  s_config.encrypt_type = parm->encrypt_type;
  s_config.min_interval_minitues = parm->min_interval_minitues;
  if (s_config.min_interval_minitues == 0) s_config.min_interval_minitues = 1;
  s_config.subject = parm->subject;
  if (parm->content_header) s_config.content_header = parm->content_header;
  s_config.store_first = parm->store_first;
  if (s_alarm_email_accumulator != NULL) delete s_alarm_email_accumulator;
  s_alarm_email_accumulator = NULL;

  email_service::get_io_service().post(on_set_config);
}

static void set_ip(const std::string& content_header)
{
    ho::lock_guard lock(s_mutex);
    if (!content_header.empty())
        s_config.content_header = content_header;
}

}  // namespace detail

void set_alarm_email_config(const alarm_email_config *parm) {
  detail::set_config(parm);
}

void set_alarm_email_ip(const std::string& content_header)
{
  detail::set_ip(content_header);
}

void alarm_email(const alarm_email_parm *parm) {
  detail::alarm_email_accumulate(parm);
}

void *email_test_start(const email_test_param *p) {
    return detail::email_test_start(p);
}

void* email_test_atcm_start(const email_test_param* p, test_attachment* ta) {
    return detail::email_test_atcm_start(p, ta);
}

void email_test_stop(void **et) { detail::email_test_stop(et); }

void set_not_accumulate(not_accumulate_callback callback) {
  s_callback = callback;
  s_not_accumulate = true;
}

void set_persian_calendar(to_persian_calendar_cb cb)
{
	s_persian_calendar = true;
	s_to_persian_cb = cb;
}

}  // namespace email2
