--博丽灵梦
--SmartAI:needRetrial(judge)

--[绮想]
sgs.ai_skill_playerchosen.qixiang = function(self,targets)
	if #self.friends == 0 then return nil end
	self:sort(self.friends, "handcard")
	return self.friends[1]
end
sgs.ai_playerchosen_intention.qixiang = -60

function fengmoBenefit(self, target)
	if not self.player:hasSkill("qixiang") then
		return false
	end
	return not target:isCurrent() and self.player:getMaxHp() > target:getHandcardNum() and self:isFriend(target)
end

--[封魔]
sgs.ai_skill_cardask["@fengmo"] = function(self, data)
	if not self:invokeTouhouJudge() then return nil end
    local target = self.player:getTag("fengmo_target"):toPlayer()

	if self:isEnemy(target)  then
		local cards= sgs.QList2Table(self.player:getCards("hs"))
		self:sortByUseValue(cards,true)
		if #cards ==0 then return "." end
		return "$" .. cards[1]:getId()
	end
	return "."

end

sgs.ai_skill_choice.fengmo = function(self, choices, data)
	return "card"
end

--[同诘]
sgs.ai_skill_invoke.tongjie_hegemony =function(self,data)
	return true
end

--[退治・国]
sgs.ai_skill_playerchosen.tuizhi_hegemony = function(self, targets)
	for _,p  in sgs.qlist(targets) do
		if self:isEnemy(p) then
			return p
		end
	end
	return nil
end

sgs.ai_playerchosen_intention.tuizhi_hegemony = function(self, from, to)
	sgs.updateIntention(from, to, self:isEnemy(to) and 30 or -20)
end
sgs.ai_cardneed.tuizhi_hegemony = function(to, card, self)
	return card:getSuit() == sgs.Card_Heart
end

--[博丽]
table.insert(sgs.ai_global_flags, "bolisource")
sgs.ai_skill_invoke.boli = function(self,data)
	local judge=data:toJudge()
	--防止没有队友时ai还无聊地发动技能
	local onlyEnemy = true
	for _,p in sgs.qlist(self.room:getOtherPlayers(self.player)) do
		if not self:isEnemy(p) then
			onlyEnemy = false
			break
		end
	end
	return not onlyEnemy and self:needRetrial(judge)
end
sgs.ai_choicemade_filter.skillInvoke.boli = function(self, player, args)
	if args[#args] == "yes" then
			sgs.bolisource = player
	end
end
sgs.ai_skill_cardask["@boli-retrial"] = function(self, data)
		local lord = getLord(self.player)
		if not sgs.bolisource  then sgs.bolisource = lord end
		if not sgs.bolisource then return "." end
		if not self:isFriend(lord) then return "." end
		local cards = sgs.QList2Table(self.player:getCards("hs"))
		local cards1={}
		for _,card in pairs(cards) do
			if card:getSuit()==sgs.Card_Heart then
				table.insert(cards1,card)
			end
		end
		local judge = data:toJudge()

		if #cards1==0 then return "." end
		return "$" .. self:getRetrialCardId(cards1, judge) or judge.card:getEffectiveId()  --tostring()
end

sgs.ai_choicemade_filter.cardResponded["@boli-retrial"] = function(self, player, args)
	if args[#args] ~= "_nil_" then
		sgs.updateIntention(player, sgs.bolisource, -80)
		sgs.bolisource = nil
	elseif sgs.bolisource then
		local lieges = player:getRoom():getOtherPlayers(sgs.bolisource)
		if lieges and not lieges:isEmpty() then
			if player:objectName() == lieges:last():objectName() then
				sgs.bolisource = nil
			end
		end
	end
end

sgs.ai_skillProperty.boli = function(self)
	return "noKingdom"
end

--雾雨魔理沙
--[魔法]
--function SmartAI:hasHeavySlashDamage(from, slash, to, getValue)
local mofa_skill = {}
mofa_skill.name = "mofa"
table.insert(sgs.ai_skills, mofa_skill)
function mofa_skill.getTurnUseCard(self)

	if self.player:hasFlag("mofa_invoked") then return nil end
	if self.player:isKongcheng() then return nil end
	if #self.enemies==0 then return false end

	local cards = self.player:getCards("hs")
	local key_names={"Duel","SavageAssault","ArcheryAttack"}
	local key_ids={}
	local slashes={}
	local slashe_ids={}
	for _,name in pairs (key_names) do
		for _,c in sgs.qlist(cards) do
			if c:isKindOf(name) and  c:isAvailable(self.player) then
				table.insert(key_ids,c:getId())
			elseif c:isKindOf("Slash") and  c:isAvailable(self.player) then
				table.insert(slashe_ids,c:getId())
				table.insert(slashes,c)
			end
		end
	end

	local temp_slash
	for _,p in pairs (self.enemies) do
		for _,s in pairs (slashes) do
			if self.player:canSlash(p,s,true) then
				if temp_slash and temp_slash:getSuit() ~=sgs.Card_Spade then
					break
				else
					temp_slash=s
				end
			end
		end
		if temp_slash and temp_slash:getSuit() ~=sgs.Card_Spade then
			break
		end
	end

	if #key_ids==0 and not temp_slash  then
		return nil
	end

	local scards={}
	local scards_without_key={}
	local others_without_key={}
	local keycard_func = function(card)
		return   table.contains(key_ids,card:getId())
			or (temp_slash and card:getId() == temp_slash:getId())
	end
	for _,card in sgs.qlist(cards) do
		if  card:getSuit()==sgs.Card_Spade and not keycard_func(card) then
				table.insert(scards_without_key,card)
		end
		if card:getSuit()==sgs.Card_Spade then
				table.insert(scards,card)
		end
		if  card:getSuit() ~=sgs.Card_Spade and not keycard_func(card)  then
				table.insert(others_without_key,card)
		end
	end

	if #scards_without_key>0 then
		self:sortByCardNeed(scards_without_key)
		return sgs.Card_Parse("@MofaCard="..scards_without_key[1]:getEffectiveId())
	elseif #others_without_key>0 then
		self:sortByCardNeed(others_without_key)
		return sgs.Card_Parse("@MofaCard="..others_without_key[1]:getEffectiveId())
	elseif #scards>0 and (#key_ids>1 or (#key_ids>0 and temp_slash)) then
			self:sortByUseValue(scards)
			return sgs.Card_Parse("@MofaCard="..scards[1]:getEffectiveId())
	end
	return false
end
sgs.ai_skill_use_func.MofaCard = function(card, use, self)
	use.card=card
end

sgs.ai_use_value.MofaCard = 4
sgs.ai_use_priority.MofaCard = 4
sgs.ai_cardneed.mofa = function(to, card, self)
	return card:getSuit()==sgs.Card_Spade
end

--[魔法 国]
sgs.ai_skill_invoke.mofa_hegemony =function(self,data)
	return true
end

--[雾雨]
local wuyuvs_skill = {}
wuyuvs_skill.name = "wuyu_attach"
table.insert(sgs.ai_skills, wuyuvs_skill)
wuyuvs_skill.getTurnUseCard = function(self)

	if self.player:hasFlag("Forbidwuyu") then return nil end

	local cards = self.player:getCards("hes") --"hs"
	cards = sgs.QList2Table(cards)
	local card
	self:sortByUseValue(cards,true)
	for _,acard in ipairs(cards)  do
		if acard:getSuit()==sgs.Card_Spade then
			card = acard
			break
		end
	end
	if not card then return nil end

	local card_id = card:getEffectiveId()
	local card_str ="@WuyuCard="..card_id
	local skillcard = sgs.Card_Parse(card_str)

	assert(skillcard)

	return skillcard
end

sgs.ai_skill_use_func.WuyuCard = function(card, use, self)

	local targets = {}
	for _,friend in ipairs(self.friends_noself) do
		if friend:hasLordSkill("wuyu") then
			if not friend:hasFlag("wuyuInvoked") then
				table.insert(targets, friend)
			end
		end
	end

	if #targets > 0 then
		use.card = card
		if use.to then
			use.to:append(targets[1])
			if use.to:length()>=1 then return end
		end
	end

end

sgs.ai_card_intention.WuyuCard = -40
sgs.ai_skillProperty.wuyu = function(self)
	return "noKingdom"
end

--SP无节操灵梦
--[赛钱]
function SmartAI:hasSkillsForSaiqian(player)
	player = player or self.player
	if player:hasSkills("xisan|yongheng|kongpiao") then
		return true
	end
	if player:hasSkills("zaozu+qiuwen") then
		return true
	end
	return false
end
local saiqianvs_skill = {}
saiqianvs_skill.name = "saiqian_attach"
table.insert(sgs.ai_skills, saiqianvs_skill)
function saiqianvs_skill.getTurnUseCard(self)
		if self.player:isKongcheng() then return nil end
		if self.player:hasFlag("ForbidSaiqian") then return nil end
		local handcards = sgs.QList2Table(self.player:getHandcards())
		local saiqian_cards={}
		self:sortByUseValue(handcards)
		if self.player:isWounded()then
			for _,c in pairs(handcards)do
				if c:getSuit()==sgs.Card_Heart then
					table.insert(saiqian_cards,c:getId())
					break
				end
			end
		end
	   if self:getOverflow() >0 or self:hasSkillsForSaiqian(self.player)  then
			local overflow=math.min(3,self:getOverflow())
			if self:hasSkillsForSaiqian() then
				overflow= math.min(3,self.player:getHandcardNum())
			end
			for var=1, overflow, 1 do
				if #saiqian_cards<overflow
					and not table.contains(saiqian_cards,handcards[var]:getId()) then
					table.insert(saiqian_cards,handcards[var]:getId())
				end
			end
	   end
		if #saiqian_cards>0 then
			local card_str= "@SaiqianCard=" .. table.concat(saiqian_cards, "+")
			return sgs.Card_Parse(card_str)
		end
		return nil
end
sgs.ai_skill_use_func.SaiqianCard = function(card, use, self)
	local targets = {}
	for _,friend in ipairs(self.friends_noself) do
		if friend:hasSkill("saiqian") then
			if not friend:hasFlag("saiqianInvoked") then
				table.insert(targets, friend)
			end
		end
	end

	if #targets > 0 then
		use.card = card
		if use.to then
			use.to:append(targets[1])
			return
		end
	end
end
sgs.ai_card_intention.SaiqianCard = -60

sgs.ai_skill_choice.saiqian= function(self, choices, data)
	local source= self.room:getCurrent()
	if not source or not source:isWounded() or not self:isFriend(source) then return "cancel_saiqian" end
	if  source:getHp()+1 > getBestHp(source) then return "cancel_saiqian" end
	if choices:match("discard_saiqian") then
		for _,c in sgs.qlist(self.player:getHandcards())do
			if c:getSuit()==sgs.Card_Heart  then
				return "discard_saiqian"
			end
		end
	end
	if self.player:getHp()>3 and choices:match("losehp_saiqian") then
		return "losehp_saiqian"
	end
	return "cancel_saiqian"
end
sgs.ai_choicemade_filter.skillChoice.saiqian = function(self, player, args)
	local choice = args[#args]
	local target = self.room:getCurrent()

	if not target or not target:isWounded() then return end
	if  choice == "losehp_saiqian" then
		sgs.updateIntention(player, target, -80)
	end
end

sgs.ai_skill_cardask["@saiqian-discard"] = function(self,data)
		local cards = sgs.QList2Table(self.player:getCards("hs"))
		if #cards==0 then return "." end
		self:sortByCardNeed(cards)
		for _,card in pairs (cards) do
			if card:getSuit()==sgs.Card_Heart then
				return "$" .. card:getId()
			end
		end
		return "."
end
sgs.ai_choicemade_filter.cardResponded["@saiqian-discard"] = function(self, player, args)
	if args[#args] ~= "_nil_" then
		local target = self.room:getCurrent()
		if not target or not target:isWounded() then return end
		sgs.updateIntention(player, target, -80)
	end
end

sgs.saiqian_suit_value = {
	heart = 4.9
}

--SP大盗魔理沙
--[借走]
--推重
sgs.dynamic_value.control_card.JiezouCard = true
sgs.ai_cardneed.jiezou = function(to, card, self)
	return card:getSuit()==sgs.Card_Spade
end
sgs.jiezou_suit_value = {
	spade = 4.9
}

local jiezou_skill = {}
jiezou_skill.name = "jiezou"
table.insert(sgs.ai_skills, jiezou_skill)
function jiezou_skill.getTurnUseCard(self)
	local cards = self.player:getCards("hes")
	cards = self:touhouAppendExpandPileToList(self.player, cards)
	cards = sgs.QList2Table(cards)
	self:sortByUseValue(cards, true)
	local spade, other
	for _, acard in ipairs(cards) do
		if acard:getSuit() == sgs.Card_Spade then
			spade = acard
			break
		elseif not other then
			other = acard
		end
	end
	local card = spade or other
	if not card then return nil end
	-- a non-spade jiezou ends the play phase, so only offer it when no enemy has a spade equip to steal
	if card:getSuit() ~= sgs.Card_Spade then
		for _, p in sgs.qlist(self.room:getOtherPlayers(self.player)) do
			if self:isEnemy(p) then
				for _, equip in sgs.qlist(p:getEquips()) do
					if equip:getSuit() == sgs.Card_Spade then return nil end
				end
			end
		end
	end
	local suit = card:getSuitString()
	local number = card:getNumberString()
	local card_id = card:getEffectiveId()
	local card_str = ("snatch:jiezou[%s:%s]=%d"):format(suit, number, card_id)
	local skillcard = sgs.Card_Parse(card_str)
	assert(skillcard)
	return skillcard
end

--[借走 国]
local jiezou_hegemony_skill = {}
jiezou_hegemony_skill.name = "jiezou_hegemony"
table.insert(sgs.ai_skills, jiezou_hegemony_skill)
function jiezou_hegemony_skill.getTurnUseCard(self)
	if self.player:hasFlag("jiezou_hegemony") then return nil end
	local cards = self.player:getCards("hes")
	cards=self:touhouAppendExpandPileToList(self.player, cards)
	cards=sgs.QList2Table(cards)
	local card
	self:sortByUseValue(cards,true)
	for _,acard in ipairs(cards) do
		if acard:getSuit() == sgs.Card_Spade then
			card = acard
			break
		end
	end
	if not card then return nil end
	local suit = card:getSuitString()
	local number = card:getNumberString()
	local card_id = card:getEffectiveId()
	local card_str = ("snatch:jiezou_hegemony[%s:%s]=%d"):format(suit, number, card_id)
	local skillcard = sgs.Card_Parse(card_str)
	assert(skillcard)
	return skillcard
end

--[收藏]
function keycard_shoucang(card)
	if card:isKindOf("Peach") or card:isKindOf("SavageAssault")
	or card:isKindOf("ArcheryAttack") or card:isKindOf("ExNihilo") then
		return true
	end
	return false
end
sgs.ai_skill_use["@@shoucang"] = function(self, prompt)
	if self:getOverflow() <= 0 then
		return "."
	end
	local needNum=math.min(4,self:getOverflow())
	local cards = sgs.QList2Table(self.player:getHandcards())
	self:sortByKeepValue(cards)
	local suits = {}
	local show={}
	for _,c in pairs(cards)do
		local suit = c:getSuitString()
		if not suits[suit] then
			suits[suit] = 1
			table.insert(show, tostring(c:getId()))
		end
		if #show>=needNum then
			break
		end
	end
	if #show>0 then
		return "@ShoucangCard=" ..table.concat(show, "+").."->."
	end
	return "."
end

--SP超魔理沙
--[爆衣]
sgs.ai_need_bear.baoyi = function(self, card,from,tos)
	from = from or self.player
	local Overflow = self:getOverflow(from) >1
	if not card:isKindOf("EquipCard") then return false end
	if self:getSameEquip(card,from) and not Overflow then
		return true
	end
	return false
end
function SmartAI:needBaoyiEquip(card,player)
	player = player or self.player
	if not player:hasSkill("baoyi") then return false end
	t =false
	Overflow = self:getOverflow() <2
	if not card:isKindOf("EquipCard") then return false end
	if self:getSameEquip(card) and Overflow then
		return true
	end
	return false
end

sgs.ai_skill_use["@@baoyi"] = function(self, prompt)
	local target_table = self:getEnemies(self.player)
	if #target_table==0 then return "." end

	local delay_num= self.player:getCards("j"):length()
	local delay_ids=self.player:getJudgingAreaID()
	delay_ids = sgs.QList2Table(delay_ids)
	local has_spade=false
	for _,c in sgs.qlist(self.player:getCards("j")) do
		if c:getSuit()== sgs.Card_Spade then
			has_spade=true
		end
	end
	if has_spade then
		return "@BaoyiCard=" .. table.concat(delay_ids, "+")
	end
	local target = sgs.ai_skill_playerchosen.zero_card_as_slash(self, self.room:getOtherPlayers(self.player))
	if not  target then
		return "@BaoyiCard="..table.concat(delay_ids, "+")
	end
	local equips={}
	for _,c in sgs.qlist(self.player:getCards("hes")) do
		if c:isKindOf("EquipCard") then
			if c:getSuit()== sgs.Card_Spade then
				if delay_num>0 then
					return "@BaoyiCard="..c:getEffectiveId().."+"..table.concat(delay_ids, "+")
				else
					return "@BaoyiCard="..c:getEffectiveId()
				end
			end
			table.insert(equips,c)
		end
	end
	if delay_num==0 then
		if #equips>0  then
			self:sortByKeepValue(equips)
			return "@BaoyiCard="..equips[1]:getEffectiveId()
		end
	else
		return "@BaoyiCard="..table.concat(delay_ids, "+")
	end
	return "."
end

sgs.ai_skill_playerchosen.baoyi = function(self, targets)
	local target = sgs.ai_skill_playerchosen.zero_card_as_slash(self, targets)
	if target then
		return target
	end
	return nil
end

sgs.ai_playerchosen_intention.baoyi = function(self, from, to)
	sgs.updateIntention(from, to, self:isEnemy(to) and 30 or -20)
end
sgs.ai_cardneed.baoyi = function(to, card, self)
	return  card:isKindOf("EquipCard")
end
sgs.baoyi_suit_value = {
	spade = 4.9
}
sgs.ai_trick_prohibit.baoyi = function(self, from, to, card)
	if not card:isKindOf("DelayedTrick")  then return false end
	if self:isFriend(from,to) then return false end
	if self.room:alivePlayerCount()==2 then
		return not from:hasArmorEffect("Vine")
	else
		return true
	end
	return true
end

--妖妖梦SP灵梦
--[职责]
function SmartAI:zhizeValue(player)
	local value=0
	for _, card in sgs.qlist(player:getHandcards()) do
		local flag = string.format("%s_%s_%s", "visible", global_room:getCurrent():objectName(), player:objectName())
		if  card:hasFlag("visible") or card:hasFlag(flag) then
			if card:isKindOf("Peach") then
				value=value+20
			end
			if card:getSuit()==sgs.Card_Heart then
				value=value+10
			end
		else
			value=value+5
		end
	end
	return value
end
sgs.ai_skill_playerchosen.zhize = function(self, targets)
	local target_table = sgs.QList2Table(targets)
	local zhize_target
	local targets={}
	local badtargets={}
	local ftargets={}
	for _,target in pairs(target_table) do
		if  self:isEnemy(target)  then
			if target:hasSkills("yongheng") then
				table.insert(badtargets,target)
			else
				table.insert(targets,target)
			end
		else
			if target:hasSkills("yongheng") then
				table.insert(ftargets,target)
			end
		end
	end
	if #targets==0 then
		for _,target in pairs(target_table) do
			if  not self:isFriend(target)  then
				table.insert(targets,target)
			end
		end
	end

	local compare_func = function(a, b)
		return self:zhizeValue(a) > self:zhizeValue(b)
	end

	local tt
	if #targets>0  then
		table.sort(targets, compare_func)
		tt= targets[1]
	elseif #badtargets>0 then
		tt= badtargets[1]
	elseif #ftargets>0 then
		tt=ftargets[1]
	else
		tt=target_table[1]
	end
	return tt
end
sgs.ai_playerchosen_intention.zhize =function(self, from, to)
	local intention = 30
	if self:isFriend(from,to)   then
		local t=true
		for _,p in pairs (self:getEnemies(from)) do
			if not p:isKongcheng() then
				t=false
				break
			end
		end
		if t then intention = 0 end
	end
	sgs.updateIntention(from, to, intention)
end

--[春息]
local chunxiTargetChoose = function(self)
	local target_table = self:getEnemies(self.player)

	if #target_table == 0 then return false end
	local chunxi_target
	self:sort(target_table, "value")
	for _,target in pairs(target_table) do
		if not chunxi_target and (not target:isKongcheng()) then
			chunxi_target=target
		else
			if (not target:isKongcheng()) and (self:isWeak(target) or target:getHandcardNum()<2) then
				chunxi_target=target
				break
			end
		end
	end
	if chunxi_target  then
		return chunxi_target
	end
end

sgs.ai_skill_use["@@chunxi"] = function(self, prompt)
	local move = self.player:getTag("chunxi_move"):toMoveOneTime()
	local selectedId
	for _, id in sgs.qlist(move.card_ids) do
		if sgs.Sanguosha:getCard(id):getSuit() == sgs.Card_Heart and self.room:getCardPlace(id) == sgs.Player_PlaceHand then
			selectedId = id
			break
		end
	end

	if selectedId then
		local target = chunxiTargetChoose(self)
		if target then
			return "@ChunxiCard=" .. tostring(selectedId) .. "->" .. target:objectName()
		end
	end
	return "."
end

sgs.ai_playerchosen_intention.chunxi = 30
sgs.ai_cardneed.chunxi = function(to, card, self)
	return card:getSuit()==sgs.Card_Heart
end
sgs.chunxi_suit_value = {
	heart = 4.0
}

--神灵庙SP灵梦
--[五欲]
function bllmwuyu_discard(player)
	local cards = sgs.QList2Table(player:getCards("hes"))
	local all_hearts={}
	for _,c in ipairs(cards) do
		if c:getSuit()==sgs.Card_Heart
		and not (c:isKindOf("Peach") or c:isKindOf("Slash") or c:isKindOf("DefensiveHorse"))
		and not c:hasFlag("AIGlobal_SearchForAnaleptic") then
			table.insert(all_hearts,c:getId())
		end
	end

	return all_hearts
end
function needSkipJudgePhase(self,player)
	if (player:containsTrick("supply_shortage") or player:containsTrick("indulgence")) then
		return true
	elseif player:containsTrick("lightning") then
		return not self:invokeTouhouJudge()
	end
	return false
end

sgs.ai_skill_cardask["@bllm-discard"] = function(self, data)
	local prompt=self.player:getTag("wuyu_prompt"):toString()
	local all_hearts=bllmwuyu_discard(self.player)
	if #all_hearts==0 then return "." end
	self:sortByKeepValue(all_hearts)

	if prompt=="bllmcaiyu" then
		return "$" .. all_hearts[1]
	elseif prompt=="bllmmingyu" then
		if not needSkipJudgePhase(self,self.player) then return "." end
		return "$" .. all_hearts[1]
	elseif prompt=="bllmshuiyu" then
		if self:getOverflow() >0 and self.player:getMaxCards()<4 then
			local num=self.player:getHandcardNum()-self.player:getMaxCards()
			if num<2 then return "." end
			return "$" .. all_hearts[1]
		end
	elseif prompt=="bllmseyu" then
		return "$" .. all_hearts[1]
	elseif prompt=="bllmshiyu" then  -- 杀的ai 于 searchForAnaleptic 后 会调用 这时必须返回真值，否则ai会有卡死
		--local mustuse=false
		--if self.player:hasFlag("Global_Dying") then
		--  mustuse=true
		--elseif sgs.Slash_IsAvailable(self.player) then --and getCardsNum("Slash", self.player, self.player) > 0
		--  mustuse=true
		--end
		--if not mustuse then return "." end
		return "$" .. all_hearts[1]
	end
	return "."
end
sgs.ai_skill_cardask["@bllmshiyu-basics"] = function(self, data)
	local cards = self.player:getHandcards()
	cards=self:touhouAppendExpandPileToList(self.player,cards)
	local anals ={}
	for _,c in sgs.qlist(cards) do
		if not c:hasFlag("AIGlobal_SearchForAnaleptic") then
			table.insert(anals, c)
		end
	end
	if #anals==0 then return "." end
	self:sortByKeepValue(anals)
	return "$" .. anals[1]:getId()
end
sgs.ai_skill_invoke.bllmwuyu = function(self,data)
	--local strs = data:toStringList()
	--local prompt =  (strs[1]:split(":"))[2]
	local prompt=self.player:getTag("wuyu_prompt"):toString()

	if prompt=="bllmcaiyu" or prompt=="bllmwuyu" then
		return true
	elseif prompt=="bllmmingyu" then
		return  needSkipJudgePhase(self,self.player)
	elseif prompt=="bllmshuiyu" then
		if self:getOverflow() >0 then
			if  self.player:getMark("@yu")>1 or self:isWeak(self.player) then
				return true
			end
		end
		return false
	elseif prompt=="bllmshiyu" then -- 杀的ai 于 searchForAnaleptic 后 会调用 这时必须返回真值，否则ai会有卡死
		local who=self.room:getCurrentDyingPlayer()
		if who and who:objectName()==self.player:objectName() then
			return true
		else
			return true
			--return sgs.Slash_IsAvailable(self.player) --and getCardsNum("Slash", self.player, self.player) > 0
		end
	elseif prompt=="bllmseyu" then
		--return  getCardsNum("Slash", self.player, self.player) > 0  and not sgs.Slash_IsAvailable(self.player)
		return true
	end
	return false
end

function sgs.ai_cardsview_valuable.bllmwuyu(self, class_name, player)
	if self:touhouClassMatch(class_name, "Analeptic")  then
		if player:isKongcheng() then return nil end
		if player:getMark("@yu")==0 then
			local hearts_e={}
			local hearts_h={}
			local others = {}
			for _,c in sgs.qlist(player:getCards("e")) do
				if c:getSuit()==sgs.Card_Heart and not c:hasFlag("AIGlobal_SearchForAnaleptic") then
					table.insert(hearts_e,c)
				end
			end
			for _,c in sgs.qlist(player:getCards("hs")) do
				if c:getSuit()==sgs.Card_Heart and not c:hasFlag("AIGlobal_SearchForAnaleptic") then
					table.insert(hearts_h,c)
				elseif not c:hasFlag("AIGlobal_SearchForAnaleptic") then
					table.insert(others,c)
				end
			end
			for _,id in sgs.qlist(player:getHandPile()) do
				local c = sgs.Sanguosha:getCard(id)
				if not c:hasFlag("AIGlobal_SearchForAnaleptic") then
					table.insert(others,c)
				end
			end

			if #hearts_e+#hearts_h==0 then
				return nil
			elseif #hearts_e+#hearts_h==1 and #others==0 then
				return nil
			end
		end
		return "@BllmShiyuCard=."
	end
end

local bllmwuyu_skill = {}
bllmwuyu_skill.name = "bllmwuyu"
table.insert(sgs.ai_skills, bllmwuyu_skill)
function bllmwuyu_skill.getTurnUseCard(self)
--此处只发动色欲
--主动食欲吃酒的ai 由slash主动触发 此处不发动
	local hearts=bllmwuyu_discard(self.player)
	if #hearts==0 and self.player:getMark("@yu")==0 then return nil end
	if sgs.Slash_IsAvailable(self.player) then return nil end
	local atLeast = 0
	if self.player:getMark("@yu")==0 then atLeast = atLeast + 1 end
	--其实还应该详细排查hearts内含有杀和不含杀的情况。
	local slash_num=getCardsNum("Slash", self.player, self.player)

	if  slash_num <= atLeast then return nil end
	return sgs.Card_Parse("@BllmWuyuCard=.")
end
sgs.ai_skill_use_func.BllmWuyuCard = function(card, use, self)
	use.card=card
end

sgs.ai_skill_choice.bllmwuyu= function(self, choices, data)
	return "bllmseyu"
end

sgs.ai_cardneed.bllmwuyu = function(to, card, self)
 return card:getSuit()==sgs.Card_Heart
end
sgs.bllmwuyu_suit_value = {
	heart = 4.9
}
sgs.ai_use_priority.BllmWuyuCard =sgs.ai_use_priority.Slash +0.2

--神灵庙SP魔理沙
--[强欲]
sgs.ai_skill_invoke.qiangyu = function(self, data)
	local qiangyutime = self.player:getMark("qiangyu")
	local willdiscardNum = qiangyutime + 2

	local move = data:toMoveOneTime()
	if willdiscardNum <= move.card_ids:length() + 3 then return true end

	local blacks = {}
	for _,c in sgs.qlist(self.player:getHandcards()) do
		if c:getSuit() == sgs.Card_Spade then
			return true
		end
	end

	return false
end

sgs.ai_skill_cardask["@qiangyu-discard"] = function(self, data)
	local blacks = {}
	for _,c in sgs.qlist(self.player:getHandcards()) do
		if c:getSuit() == sgs.Card_Spade then
			table.insert(blacks, c)
		end
	end
	if #blacks > 0 then
		self:sortByUseValue(blacks)
		return "$" .. blacks[1]:getId()
	end

	local cards = sgs.QList2Table(self.player:getHandcards())
	self:sortByUseValue(cards)
	local ids = {}
	for _, c in ipairs (cards) do
		table.insert(ids, c:getId())
		if #ids >= self.player:getMark("qiangyu") + 1 then break end
	end
	return "$" .. table.concat(ids, "+")
end

sgs.ai_cardneed.qiangyu = function(to, card, self)
	if not self:willSkipPlayPhase(to) then
		return  card:getSuit()==sgs.Card_Spade
	end
end
sgs.qiangyu_suit_value = {
	spade = 4.9
}

--[魔开]
sgs.ai_skill_cardask["@mokai"] = function(self, data)
	local cards = {}
	for _,c in sgs.qlist(self.player:getCards("hes")) do
		if c:isKindOf("EquipCard") then
			table.insert(cards,c)
		end
	end
	if #cards == 0 then
		return "."
	end
	if self.player:getPhase() == sgs.Player_NotActive then
		self:sortByCardNeed(cards)
	else
		self:sortByUseValue(cards)
	end
	return "$" .. cards[1]:getId()
end

sgs.ai_cardneed.mokai = function(to, card, self)
	if not self:willSkipPlayPhase(to) then
		return card:isKindOf("TrickCard") or card:isKindOf("EquipCard")
	end
end

--神灵庙SP早苗
--[私欲]
-- ??

--神灵庙SP妖梦
--[死欲]
sgs.ai_slash_prohibit.hpymsiyu = function(self, from, to, card)
	if self:isFriend(from,to) then
		return false
	end
	local callback=sgs.ai_damage_prohibit["hpymsiyu"]
	local damage = sgs.DamageStruct(card, from, to, 1, self:touhouDamageNature(card,from,to))
	return callback(self, from, to, damage)
end
sgs.ai_trick_prohibit.hpymsiyu = function(self, from, to, card)
	if self:isFriend(from,to) then return false end
	local isDamage=false
	if ( card:isKindOf("Duel") or card:isKindOf("AOE") or card:isKindOf("FireAttack")
			or sgs.dynamic_value.damage_card[card:getClassName()]) then
		isDamage=true
	end
	if isDamage then
		local callback=sgs.ai_damage_prohibit["hpymsiyu"]
		local damage = sgs.DamageStruct(card, from, to, 1, self:touhouDamageNature(card,from,to))
		return callback(self, from, to, damage)
	end
	return false
end
sgs.ai_damage_prohibit.hpymsiyu = function(self, from, to, damage)
	if not to:hasSkills("hpymsiyu+juhe") then return false end
	if to:getPhase() ~=sgs.Player_NotActive then return false end
	if self:isFriend(from,to) then return false end
	--强制不去集火
	for _,p in sgs.qlist(self.room:getOtherPlayers(to)) do
		if not self:isFriend(from,p) then
			return true
		end
	end
	--后面的暂且不管了。。。。
	if self:touhouDamage(damage,from,to).damage < to:getHp() then
		return false
	end
	if to:containsTrick("indulgence") or to:containsTrick("supply_shortage") then
		return true
	end
	if not to:faceUp() then
		return true
	end
	local recoverNum = self:getAllPeachNum(to) + getCardsNum("Analeptic", to, self.player)
	return recoverNum>0
end

function SmartAI:touhouBreakDamage(damage,to)
	if to:hasSkill("hpymsiyu") and to:getPhase()==sgs.Player_NotActive then
		if to:getHp()>0   then
			return damage.damage>= to:getHp()
		else
			return damage.damage>0
		end
	end
	return false
end

sgs.ai_skill_invoke.hpymsiyu =  true

--[居合]
-- 摸牌阶段多摸 3 张, 然后弃 X 张手牌 (X = 当前体力)。
-- 只有体力 > 5 时弃牌才明显亏过收益, 其余情况必定发动。
sgs.ai_skill_invoke.juhe = function(self, data)
	return self.player:getHp() <= 5
end
--sgs.ai_skill_discard.juhe = sgs.ai_skill_discard.gamerule
sgs.ai_skill_discard.juhe = function(self,discard_num)
	local Weapon=self.player:getWeapon()
	local Distance=self.player:getOffensiveHorse()
	if  Distance and Weapon then
		local gamerule = sgs.QList2Table(self.player:getCards("hs"))
		self:sortByKeepValue(gamerule,false)
		local gamerule_discard={}
		for var=1, discard_num ,1 do
			table.insert(gamerule_discard,gamerule[var]:getId())
		end
		return gamerule_discard
	end
	local cards = {}
	local tmp_dis
	local weapons={}
	for _,c in sgs.qlist(self.player:getCards("hs")) do
		if not Distance and c:isKindOf("OffensiveHorse") and not tmp_dis then
			tmp_dis=c
		elseif not Weapon and c:isKindOf("Weapon") then
				table.insert(weapons,c)
		else
			table.insert(cards,c)
		end
	end
	if #weapons>1 then
		self:sortByUseValue(weapons,false)
		for var=2, #weapons ,1 do
			table.insert(cards,weapons[var])
		end
	end

	self:sortByKeepValue(cards)
	local to_discard = {}
	for var=1, discard_num ,1 do
		table.insert(to_discard,cards[var]:getId())
	end
	return to_discard
end

--旧作SP灵梦
--[阴阳]
local yinyang_skill = {}
yinyang_skill.name = "yinyang"
table.insert(sgs.ai_skills, yinyang_skill)
yinyang_skill.getTurnUseCard = function(self)
	if self.player:hasUsed("YinyangCard") then return nil end
	return sgs.Card_Parse("@YinyangCard=.")
end
sgs.ai_skill_use_func.YinyangCard=function(card,use,self)
	--local heart = getKnownCard(self.player, self.player, "heart", viewas, "hs", false)

	local red = getKnownCard(self.player, self.player, "red", viewas, "hs", false)
	local black = getKnownCard(self.player, self.player, "black", viewas, "hs", false)
	if red > 0 and black > 0 then
		local targets = {}
		for _,p in sgs.qlist(self.room:getOtherPlayers(self.player)) do
			if not p:isKongcheng() then
				if self:isFriend(p) and p:isWounded() then
					table.insert(targets, p)
				elseif self:isEnemy(p) and not self:isWeak(self.player) then
					table.insert(targets, p)
				end
			end
		end
		self:sort(targets,"hp")
		if #targets >0 then
			use.card = card
			if use.to then
				use.to:append(targets[1])
				if use.to:length() >= 1 then return end
			end
		end
	end
end
sgs.ai_skill_cardask["@yinyang_discard"] = function(self, data)
	local cards = sgs.QList2Table(self.player:getHandcards())
	if self.player:getPhase() == sgs.Player_Play then
		local target = self.player:getTag("yinyang_target"):toPlayer()
		local card = self.player:getTag("yinyang_card"):toCard()

		local same = target and not self:isFriend(target)
		if card then
			local tmp = {}
			local hearts = {}
			for _,c in pairs (cards) do
				if same == c:sameColorWith(card) then
					table.insert(tmp, c)
					if c:getSuit() == sgs.Card_Heart and self.player:hasSkill("lingji") then
						table.insert(hearts, c)
					end
				end
			end

			self:sortByCardNeed(hearts)
			if #hearts > 0 then return "$" .. hearts[1]:getId() end
			self:sortByCardNeed(tmp)
			if #tmp > 0 then  return "$" .. tmp[1]:getId() end
		end
	end

	self:sortByCardNeed(cards)
	return "$" .. cards[1]:getId()
end

--[灵击]
sgs.ai_skill_playerchosen.lingji = function(self, targets)
	local target_table =sgs.QList2Table(targets)
	self:sort(target_table, "hp")
	for _,p in pairs (target_table) do
		if self:isEnemy(p) then
			local fakeDamage=sgs.DamageStruct()
			fakeDamage.card=nil
			fakeDamage.nature= sgs.DamageStruct_Normal
			fakeDamage.damage=1
			fakeDamage.from=self.player
			fakeDamage.to=p
			local willDamage = self:touhouNeedAvoidAttack(fakeDamage, self.player, p)
			if willDamage then
				return p
			end
		end
	end
	return nil
end
sgs.ai_playerchosen_intention.lingji = 60
sgs.ai_cardneed.lingji = function(to, card, self)
	return card:getSuit()==sgs.Card_Heart
end
sgs.lingji_suit_value = {
	heart = 4.8
}

--旧作SP魔理沙
--[偷师]
sgs.ai_skill_use["@@toushi"] = function(self, prompt)
	local cards = {}
	for _,c in sgs.qlist(self:touhouAppendExpandPileToList(self.player, self.player:getCards("hes"))) do
		if not c:isKindOf("TrickCard") then --or c:getSuit() == sgs.Card_Spade
			table.insert(cards, c)
		end
	end
	if #cards == 0 then return "." end
	self:sortByUseValue(cards, true)

	local dummy_use = { isDummy = true, to = sgs.SPlayerList() }
	local cardname=self.player:property("toushi_card"):toString()
	local card=sgs.cloneCard(cardname, cards[1]:getSuit(), cards[1]:getNumber())
	card:addSubcard(cards[1])
	card:setSkillName("toushi")
	card:deleteLater()
	local target
	if card:isKindOf("TrickCard") then
		self:useTrickCard(card, dummy_use)
	else
		self:useBasicCard(card, dummy_use)
	end

	if not dummy_use.card then return false end
	if dummy_use.to:isEmpty() then
		if card:isKindOf("IronChain") then
			return "."
		end
		return dummy_use.card:toString()
	else
		local target_objectname = {}
		if card:isKindOf("IronChain") then
			for _, p in sgs.qlist(dummy_use.to) do
				if (self:isEnemy(p) and not p:isChained())
				or (self:isFriend(p) and p:isChained())then
					table.insert(target_objectname, p:objectName())
				end
				if #target_objectname==2 then break end
			end
		else
			for _, p in sgs.qlist(dummy_use.to) do
				if self:isEnemy(p) then
					table.insert(target_objectname, p:objectName())
					target=p
					break
				end
			end
		end

		--[[if card:isKindOf("Collateral") then
			local victim
			for _,p in sgs.qlist(self.room:getOtherPlayers(target))do
				if self:isEnemy(p) and target:canSlash(p,nil,true) then
					table.insert(target_objectname, p:objectName())
					victim=p
					break
				end
			end
			if not victim then
				return "."
			end
		end]]
		if #target_objectname>0 then
			return dummy_use.card:toString() .. "->" .. table.concat(target_objectname, "+")
		end
	end
	return "."
end
sgs.ai_cardneed.toushi = function(to, card, self)
	return card:isKindOf("BasicCard") or card:getSuit() == sgs.Card_Spade
end

--[魔力]
sgs.ai_skill_playerchosen.moli = function(self, targets)
	targets=sgs.QList2Table(targets)
	self:sort(targets,"hp")
	for _,p in pairs(targets) do
		if (self:isFriend(p) and p:isWounded() and getBestHp(p) > p:getHp()) then
			return p
		end
	end
	return nil
end
sgs.ai_playerchosen_intention.moli = -70
sgs.ai_no_playerchosen_intention.moli =function(self, from)
	local lord =self.room:getLord()
	if lord and  lord:isWounded() and getBestHp(lord) > lord:getHp()  then
		sgs.updateIntention(from, lord, 10)
	end
end

--绀珠传SP铃仙
--[波动]
local bodong_skill = {}
bodong_skill.name = "bodong"
table.insert(sgs.ai_skills, bodong_skill)
function bodong_skill.getTurnUseCard(self)
		if self.player:hasUsed("BodongCard") then return nil end
		if not self.player:canDiscard(self.player, "hs") then return nil end
		local cards = sgs.QList2Table(self.player:getCards("hs"))
		self:sortByUseValue(cards)
		return sgs.Card_Parse("@BodongCard="..cards[1]:getEffectiveId())
end
sgs.ai_skill_use_func.BodongCard = function(card, use, self)
		self:sort(self.enemies, "defense")
		local targets = {}

			for _, p in ipairs(self.enemies) do
				if #targets >= 3 then
					break
				end
				local num = p:getCards("e"):length() - p:getBrokenEquips():length()
				local available = math.min(num,3)
				if num > 0 then
					for i=1, num  do
						table.insert(targets, p)
						if #targets >= 3 then
							break
						end
					end
				end
			end

		if #targets > 0 then
			use.card = card
			if  use.to then
				for _,p in ipairs (targets) do
					use.to:append(p)
				end
				return
			end  --use.to:length() >= 1
		end
end

sgs.ai_use_value.BodongCard = 8
sgs.ai_use_priority.BodongCard =7
sgs.ai_card_intention.BodongCard = 20

--[幻胧]
--幻胧现在无脑摸好了
sgs.ai_skill_invoke.huanlong =  true
--sgs.ai_choicemade_filter.cardChosen.huanlong = sgs.ai_choicemade_filter.cardChosen.dismantlement

--神灵庙SP早苗
--[私欲]
local dfgzmsiyu_skill = {}
dfgzmsiyu_skill.name = "dfgzmsiyu"
table.insert(sgs.ai_skills, dfgzmsiyu_skill)
local dfgzmsiyu_is_qishu = function(card)
	return card:isKindOf("Slash") or card:isNDTrick()
end
function dfgzmsiyu_skill.getTurnUseCard(self)
	if self.player:hasUsed("DfgzmSiyuCard") then return nil end
	local cards = self.player:getCards("hs")
	if cards:isEmpty() then return nil end
	local list = sgs.QList2Table(cards)

	-- qishu: the last hand card may be a Slash or a normal trick (extra targets unlimited);
	-- keep one such card in hand, give away the rest (1 or 2 cards)
	local can_qishu = self.player:hasSkill("qishu")
	local qishu_card
	if can_qishu then
		for _, c in ipairs(list) do
			if dfgzmsiyu_is_qishu(c) then
				qishu_card = c
				break
			end
		end
	end
	local chosen
	if qishu_card then
		-- qishu is possible: avoid giving away the only qishu-capable card, else prefer a heart card
		-- for a friend with chunxi/xingyun (still keep the qishu card)
		local friend_heart
		for _, p in ipairs(self.friends_noself) do
			if p:hasSkills("chunxi|xingyun") then
				for _, c in ipairs(list) do
					if c ~= qishu_card and c:getSuit() == sgs.Card_Heart and c ~= friend_heart then
						friend_heart = c
						break
					end
				end
				if friend_heart then break end
			end
		end
		if friend_heart then
			chosen = friend_heart
		else
			for _, c in ipairs(list) do
				if c ~= qishu_card then
					chosen = c
					break
				end
			end
			if not chosen then chosen = qishu_card end
		end
	end
	if not chosen then
		self:sortByKeepValue(list)
		chosen = list[1]
	end
	sgs.ai_use_priority.DfgzmSiyuCard = (qishu_card and can_qishu) and 8 or 0
	if chosen then
		return sgs.Card_Parse("@DfgzmSiyuCard=" .. chosen:getEffectiveId())
	end
	return nil
end
sgs.ai_use_value.DfgzmSiyuCard = 6
sgs.ai_skill_use_func.DfgzmSiyuCard = function(card, use, self)
	local target
	local subcards = sgs.QList2Table(card:getSubcards())
	local any_heart = false
	for _, id in ipairs(subcards) do
		if sgs.Sanguosha:getCard(id):getSuit() == sgs.Card_Heart then
			any_heart = true
			break
		end
	end
	-- 友方有春息/幸运且我们给得起红桃, 就优先交给他(联动)
	-- 奇术: 如果我们还留着别的杀/普通锦囊当最后的手牌, 给红桃也不影响奇术
	if any_heart then
		for _, p in ipairs(self.friends_noself) do
			if p:hasSkills("chunxi|xingyun") then
				target = p
				break
			end
		end
	end
	if not target then
		self:sort(self.enemies, "handcard")
		for var = #self.enemies, 1, -1 do
			local e = self.enemies[var]
			if e:hasSkills("chunxi|xingyun") then
				target = e
				break
			elseif not e:hasSkills("chunxi|xingyun") then
				target = e
				break
			end
		end
		if not target and #self.enemies > 0 then target = self.enemies[#self.enemies] end
	end
	if target then
		use.card = card
		if use.to then
			use.to:append(target)
		end
	end
end
-- end of turn doGongxin: take the best card from an enemy, the cheapest from a friend
sgs.ai_skill_cardchosen.dfgzmsiyu = function(self, who, flags)
	local cards = sgs.QList2Table(who:getCards("hs"))
	if #cards == 0 then return nil end
	local inverse = not self:isFriend(who)
	self:sortByKeepValue(cards, inverse)
	return cards[1]
end

--魔理沙
--[勤勉] 当你的♠牌从手牌里被弃置或从装备区里移出后，你可以摸一张牌
sgs.ai_skill_invoke.qinmian = true

--早苗SP (sanae_slm)
--[奇术] 锁定技; 无需 AI 钩子（由 AI 出牌逻辑自然利用最后一张手牌）
--[私欲] 已在前面实现
