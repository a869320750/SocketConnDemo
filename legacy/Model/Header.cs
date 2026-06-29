using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;

namespace Model
{
    public class Header
    {
        /// <summary>
        /// 数据长度
        /// </summary>
        public string length { get; set; }
        public string APName { get; set; }
        public string kind { get; set; }
        public string rc { get; set; }
        public string NodeId { get; set; }
        public string date { get; set; }
        public string time { get; set; }
        public string yubei1 { get; set; }
        public string yubei2 { get; set; }
        public string messageNo { get; set; }
        /// <summary>
        /// 尾部校验位
        /// </summary>
        public byte ETX { get; set; }
    }
}
