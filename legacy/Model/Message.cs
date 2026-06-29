using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Text;
using System.Threading.Tasks;

namespace Model
{
    /// <summary>
    /// 报文类
    /// 包含解析后的报文的各项属性
    /// </summary>
    public class Message
    {
        public Message()
        {
            heat_steelid_h_l2 = null;
        }
        public String desno { get; set; }
        public String steelgrade { get; set; }
        public String prodate_l2 { get; set; }
        public DateTime prodate { get; set; }
        public String shift { get; set; }
        public String crew { get; set; }
        public String ladleno { get; set; }
        public String ladled { get; set; }
        public String ladlet { get; set; }
        public String heat_steelgrade { get; set; }
        public string heat_steelid_h_l2 { get; set; }
        public string heat_steelid_e_l2 { get; set; }
        public string heat_steelid { get; set; }
        public String heat_pono { get; set; }
        public string bof_steelid_h_l2 { get; set; }
        public string bof_steelid_e_l2 { get; set; }
        public string bof_steelid { get; set; }
        public String bof_pono { get; set; }
        public string end_steelid_h_l2 { get; set; }
        public string end_steelid_e_l2 { get; set; }
        public string end_steelid { get; set; }
        public String end_pono { get; set; }
        public String heat_s { get; set; }
        public String result_s { get; set; }
        public String hmp_s { get; set; }
        public String hmp_update_s { get; set; }
        public String heat_hmp_type { get; set; }
        public String heat_hmp_end_date { get; set; }
        public String heat_hmp_end_time { get; set; }
        public String ladle_wgt { get; set; }
        public String mao_wgt { get; set; }
        public String jing_wgt { get; set; }
        public String tmp { get; set; }
        public String s_late { get; set; }
        public String ladle_dd_date { get; set; }
        public String ladle_dd_time { get; set; }
        public String ladle_dd_jw_date { get; set; }
        public String ladle_dd_jw_time { get; set; }
        public String ladle_lk_jw_date { get; set; }
        public String ladle_lk_jw_time { get; set; }
        public String ladle_dl_date { get; set; }
        public String ladle_dl_time { get; set; }
        public String hmp_wgt_mao { get; set; }
        public String hmp_wgt_jing { get; set; }
        public String h_slag_start_date { get; set; }
        public String h_slag_start_time { get; set; }
        public String h_slag_end_date { get; set; }
        public String h_slag_end_time { get; set; }
        public String h_slag_dura { get; set; }
        public String h_slag_n { get; set; }
        public String h_slag_make_start_date { get; set; }
        public String h_slag_make_start_time { get; set; }
        public String h_slag_make_end_date { get; set; }
        public String h_slag_make_end_time { get; set; }
        public String h_slag_make_dura { get; set; }
        public String h_slag_make_n { get; set; }
        public String h_slag_sle { get; set; }
        public String h_slag_slagwgt { get; set; }
        public String e_slag_start_date { get; set; }
        public String e_slag_start_time { get; set; }
        public String e_slag_end_date { get; set; }
        public String e_slag_end_time { get; set; }
        public String e_slag_dura { get; set; }
        public String e_slag_n { get; set; }
        public String e_slag_make_start_date { get; set; }
        public String e_slag_make_start_time { get; set; }
        public String e_slag_make_end_date { get; set; }
        public String e_slag_make_end_time { get; set; }
        public String e_slag_make_dura { get; set; }
        public String e_slag_make_n { get; set; }
        public String e_slag_sle { get; set; }
        public String e_slag_slagwgt { get; set; }
        public String slag_bsl { get; set; }
        public String des_s { get; set; }
        public String jsq1 { get; set; }
        public String jsq2 { get; set; }
        public String jsq3 { get; set; }

        public override string ToString()
        {
            string result = "";
            result += "'" + desno + "',";
            result += "'" + steelgrade + "',";
            result += "'" + prodate_l2 + "',";
            result += "'" + prodate + "',";
            result += "'" + shift + "',";
            result += "'" + crew + "',";
            result += "'" + ladleno + "',";
            result += "'" + ladled + "',";
            result += "'" + ladlet + "',";
            result += "'" + heat_steelgrade + "',";
            result += "'" + heat_steelid_h_l2 + "',";
            result += "'" + heat_steelid_e_l2 + "',";
            result += "'" + heat_steelid + "',";
            result += "'" + heat_pono + "',";
            result += "'" + bof_steelid_h_l2 + "',";
            result += "'" + bof_steelid_e_l2 + "',";
            result += "'" + bof_steelid + "',";
            result += "'" + bof_pono + "',";
            result += "'" + end_steelid_h_l2 + "',";
            result += "'" + end_steelid_e_l2 + "',";
            result += "'" + end_steelid + "',";
            result += "'" + end_pono + "',";
            result += "'" + heat_s + "',";
            result += "'" + result_s + "',";
            result += "'" + hmp_s + "',";
            result += "'" + hmp_update_s + "',";
            result += "'" + heat_hmp_type + "',";
            result += "'" + heat_hmp_end_date + "',";
            result += "'" + heat_hmp_end_time + "',";
            result += "'" + ladle_wgt + "',";
            result += "'" + mao_wgt + "',";
            result += "'" + jing_wgt + "',";
            result += "'" + tmp + "',";
            result += "'" + s_late + "',";
            result += "'" + ladle_dd_date + "',";
            result += "'" + ladle_dd_time + "',";
            result += "'" + ladle_dd_jw_date + "',";
            result += "'" + ladle_dd_jw_time + "',";
            result += "'" + ladle_lk_jw_date + "',";
            result += "'" + ladle_lk_jw_time + "',";
            result += "'" + ladle_dl_date + "',";
            result += "'" + ladle_dl_time + "',";
            result += "'" + hmp_wgt_mao + "',";
            result += "'" + hmp_wgt_jing + "',";
            result += "'" + h_slag_start_date + "',";
            result += "'" + h_slag_start_time + "',";
            result += "'" + h_slag_end_date + "',";
            result += "'" + h_slag_end_time + "',";
            result += "'" + h_slag_dura + "',";
            result += "'" + h_slag_n + "',";
            result += "'" + h_slag_make_start_date + "',";
            result += "'" + h_slag_make_start_time + "',";
            result += "'" + h_slag_make_end_date + "',";
            result += "'" + h_slag_make_end_time + "',";
            result += "'" + h_slag_make_dura + "',";
            result += "'" + h_slag_make_n + "',";
            result += "'" + h_slag_sle + "',";
            result += "'" + h_slag_slagwgt + "',";
            result += "'" + e_slag_start_date + "',";
            result += "'" + e_slag_start_time + "',";
            result += "'" + e_slag_end_date + "',";
            result += "'" + e_slag_end_time + "',";
            result += "'" + e_slag_dura + "',";
            result += "'" + e_slag_n + "',";
            result += "'" + e_slag_make_start_date + "',";
            result += "'" + e_slag_make_start_time + "',";
            result += "'" + e_slag_make_end_date + "',";
            result += "'" + e_slag_make_end_time + "',";
            result += "'" + e_slag_make_dura + "',";
            result += "'" + e_slag_make_n + "',";
            result += "'" + e_slag_sle + "',";
            result += "'" + e_slag_slagwgt + "',";
            result += "'" + slag_bsl + "',";
            result += "'" + des_s + "',";
            result += "'" + jsq1 + "',";
            result += "'" + jsq2 + "',";
            result += "'" + jsq3 + "'";

            return result;
        }
        public byte[] ToByte()
        {
            byte[] result=new byte[10*1024];

            return result;
        }

    }
}
