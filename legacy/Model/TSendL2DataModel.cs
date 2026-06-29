using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;

namespace Model
{
    /// <summary>
    /// 脚本：
    /// CREATE TABLE "KR"."T_SEND_L2_DATA" (
    /// "DESNO" DECIMAL(8 , 0) NOT NULL,
    /// "AUTOSLAG_BEFORE" DECIMAL(1 , 0), 
    /// "AUTOSLAG_AFTER" DECIMAL(1 , 0),
    /// "MSG_STATUS" DECIMAL(1 , 0) DEFAULT 0,
    /// "MSG_TIME" TIMESTAMP DEFAULT CURRENT TIMESTAMP
    ///)
    ///ORGANIZE BY ROW
    ///DATA CAPTURE NONE
    ///COMPRESS NO;

    ///   ALTER TABLE "KR"."T_SEND_L2_DATA" ADD CONSTRAINT "T_SEND_L2_DATA_PK" PRIMARY KEY
    ///    ("DESNO");
    /// </summary>
    public class TSendL2DataModel
    {
        public int Desno { get; set; }
        /// <summary>
        ///0=人工干预；1=自动；-1=未扒渣
        /// </summary>
        public int AutoSlagBefore { get; set; }
        /// <summary>
        /// 0=人工干预；1=自动；-1=未扒渣
        /// </summary>
        public int AutoSlagAfter { get; set; }
        /// <summary>
        /// 0=未读取；1=已读取；-1=发送失败
        /// </summary>
        public int MsgStatus { get; set; }
        public DateTime MsgTime { get; set; }

    }
}
